#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Stepper.h>
#include <Firebase_ESP_Client.h>

// Wi-Fi credentials
#define WIFI_SSID "asd"
#define WIFI_PASSWORD "12345678"

// Firebase credentials
#define API_KEY "AIzaSyCY1ooT8l_UJUaOgTXRqzg7XWjIcJwJXfs"
#define DATABASE_URL "https://my-fist-project-1afca-default-rtdb.asia-southeast1.firebasedatabase.app"

// Firebase objects
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDR 0x3C
#define OLED_SDA 14
#define OLED_SCL 15

#define IN1 12
#define IN2 13
#define IN3 2
#define IN4 4

#define LIMIT_SWITCH_PIN 16
#define BUZZER_PIN 0

const int stepsPerRev = 2048;
const float stepAngle = 360.0 / 22.0;
const int stepsPerPocket = stepsPerRev * stepAngle / 360.0;

Stepper stepper(stepsPerRev, IN1, IN3, IN2, IN4);
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

int currentPosition = 0;
bool homed = false;

unsigned long lastCheck = 0;

void setup() {
  Serial.begin(115200);

  pinMode(LIMIT_SWITCH_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);

  Wire.begin(OLED_SDA, OLED_SCL);
  display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  displayDisplay("Connecting...");

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("WiFi connected");
  displayDisplay("WiFi OK");

  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  if (Firebase.ready()) {
    Serial.println("Firebase connected");
    displayDisplay("Firebase OK");
  }

  stepper.setSpeed(10);
  homePosition();
}

void loop() {
  if (Firebase.ready() && millis() - lastCheck > 5000) {  // check every 5s
    lastCheck = millis();

    if (Firebase.RTDB.getInt(&fbdo, "/pillbox/id")) {
      int targetId = fbdo.intData();
      Serial.print("Received ID: ");
      Serial.println(targetId);

      if (targetId >= 1 && targetId <= 22) {
        moveToSlot(targetId);
      }
    } else {
      Serial.println("Failed to read Firebase");
      Serial.println(fbdo.errorReason());
    }
  }
}

void homePosition() {
  Serial.println("Homing...");
  while (digitalRead(LIMIT_SWITCH_PIN) == HIGH) {
    stepper.step(-1);
  }
  currentPosition = 0;
  homed = true;
  displayDisplay("Homed");
  Serial.println("✅ Homed");
}

void moveToSlot(int targetId) {
  if (!homed) {
    Serial.println("❌ Not homed yet");
    return;
  }

  int deltaSteps = (targetId - currentPosition) * stepsPerPocket;
  Serial.print("➡ Moving to ID ");
  Serial.println(targetId);
  Serial.print("Steps: ");
  Serial.println(deltaSteps);

  stepper.step(deltaSteps);
  currentPosition = targetId;

  buzz();
  displayDisplay("ID: " + String(targetId));
}

void buzz() {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(300);
  digitalWrite(BUZZER_PIN, LOW);
}

void displayDisplay(String text) {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 20);
  display.println(text);
  display.display();
}
