#include <WiFi.h>
#include <Firebase_ESP_Client.h>

// Provide the token generation process info
#include "addons/TokenHelper.h" 

// Replace with your WiFi credentials
#define WIFI_SSID "asd"
#define WIFI_PASSWORD "12345678"

// Replace with your Firebase project credentials
#define API_KEY "AIzaSyCY1ooT8l_UJUaOgTXRqzg7XWjIcJwJXfs"
#define DATABASE_URL "https://my-fist-project-1afca-default-rtdb.asia-southeast1.firebasedatabase.app"

// Declare Firebase objects
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

void setup() {
  Serial.begin(115200);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }
  Serial.println("\n✅ WiFi connected");

  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  // Anonymous sign-in
  auth.user.email = "";
  auth.user.password = "";

  // Start Firebase
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  Serial.print("⏳ Waiting for Firebase ready");
  while (!Firebase.ready()) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\n✅ Firebase is ready");

  // Test write
  if (Firebase.RTDB.setString(&fbdo, "/test/message", "Hello from ESP32-CAM")) {
    Serial.println("✅ Data written to Firebase!");
  } else {
    Serial.print("❌ Firebase write failed: ");
    Serial.println(fbdo.errorReason());
  }
}

void loop() {}
