#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "esp_camera.h"
#include "time.h"

// OLED Config
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
#define I2C_SDA 14
#define I2C_SCL 15

// Stepper Motor Pins
#define IN1 12
#define IN2 13
#define IN3 2
#define IN4 4

// WiFi
const char* ssid = "asd";
const char* password = "12345678";

// Firebase Config
#define API_KEY "AIzaSyCY1ooT8l_UJUaOgTXRqzg7XWjIcJwJXfs"
#define DATABASE_URL "https://my-fist-project-1afca-default-rtdb.asia-southeast1.firebasedatabase.app/"
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// Time
const char* ntpServer = "pool.ntp.org";
unsigned long lastDetectedTime = 0;
const unsigned long debounceDelay = 10000; // 10s debounce

// Stepper config
int currentPocket = 0;
const int totalPockets = 22;
const float stepAngle = 360.0 / totalPockets;
int stepSequence[8][4] = {
  {1, 0, 0, 0}, {1, 1, 0, 0}, {0, 1, 0, 0}, {0, 1, 1, 0},
  {0, 0, 1, 0}, {0, 0, 1, 1}, {0, 0, 0, 1}, {1, 0, 0, 1}
};

void rotateToPocket(int pocket) {
  int steps = (pocket - currentPocket + totalPockets) % totalPockets;
  int totalSteps = steps * (512 / totalPockets); // 512 steps for 360°
  for (int i = 0; i < totalSteps; i++) {
    for (int j = 0; j < 8; j++) {
      digitalWrite(IN1, stepSequence[j][0]);
      digitalWrite(IN2, stepSequence[j][1]);
      digitalWrite(IN3, stepSequence[j][2]);
      digitalWrite(IN4, stepSequence[j][3]);
      delay(2);
    }
  }
  currentPocket = pocket;
}

void sendLogToFirebase() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return;

  char timestamp[32];
  strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", &timeinfo);

  String path = "/medication_logs/" + String(millis());
  FirebaseJson json;
  json.set("timestamp", timestamp);
  json.set("pocket", currentPocket);
  json.set("taken", true);

  if (Firebase.RTDB.setJSON(&fbdo, path.c_str(), &json)) {
    Serial.println("✅ Log sent to Firebase");
  } else {
    Serial.println("❌ Firebase send failed: " + fbdo.errorReason());
  }
}

bool detectPillTaken() {
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) return false;

  int pixelSum = 0;
  for (int i = 0; i < fb->len; i++) pixelSum += fb->buf[i];
  esp_camera_fb_return(fb);

  static int previousSum = 0;
  bool diff = abs(pixelSum - previousSum) > 10000; // adjust threshold
  previousSum = pixelSum;
  return diff;
}

void setup() {
  Serial.begin(115200);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  Wire.begin(I2C_SDA, I2C_SCL);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();

  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 0);
  display.println("Connecting WiFi...");
  display.display();

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }
  Serial.println("✅ WiFi connected");

  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  configTime(0, 0, ntpServer);

  camera_config_t configCam;
  configCam.ledc_channel = LEDC_CHANNEL_0;
  configCam.ledc_timer = LEDC_TIMER_0;
  configCam.pin_d0 = 5;
  configCam.pin_d1 = 18;
  configCam.pin_d2 = 19;
  configCam.pin_d3 = 21;
  configCam.pin_d4 = 36;
  configCam.pin_d5 = 39;
  configCam.pin_d6 = 34;
  configCam.pin_d7 = 35;
  configCam.pin_xclk = 0;
  configCam.pin_pclk = 22;
  configCam.pin_vsync = 25;
  configCam.pin_href = 23;
  configCam.pin_sscb_sda = 26;
  configCam.pin_sscb_scl = 27;
  configCam.pin_pwdn = 32;
  configCam.pin_reset = -1;
  configCam.xclk_freq_hz = 20000000;
  configCam.pixel_format = PIXFORMAT_GRAYSCALE;
  configCam.frame_size = FRAMESIZE_QQVGA;
  configCam.fb_count = 1;

  if (!esp_camera_init(&configCam)) {
    Serial.println("✅ Camera ready");
  } else {
    Serial.println("❌ Camera init failed");
  }

  rotateToPocket(1); // Example: move to pocket 1
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("Pocket: 1");
  display.display();
}

void loop() {
  if (detectPillTaken()) {
    unsigned long now = millis();
    if (now - lastDetectedTime > debounceDelay) {
      sendLogToFirebase();
      lastDetectedTime = now;
    }
  }
  delay(2000);
}
