/*
 * ESP32 Firebase Relay Control
 * This code reads from Firebase and controls relays based on ManualControl paths
 * 
 * REQUIRED LIBRARIES:
 * - FirebaseESP32 (install from Library Manager)
 * - WiFi (built-in)
 */

#include <WiFi.h>
#include <FirebaseESP32.h>

// ==================== CONFIGURATION ====================
// WiFi Credentials
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"

// Firebase Configuration
#define FIREBASE_HOST "smart-warehouse-98e22-default-rtdb.asia-southeast1.firebasedatabase.app"
#define FIREBASE_AUTH "YOUR_FIREBASE_AUTH_TOKEN"  // Get from Firebase Console → Project Settings → Service Accounts

// Relay Pin Configuration (CHANGE THESE TO YOUR ACTUAL PINS)
#define RELAY_LED_PIN 2      // GPIO pin for LED relay
#define RELAY_SERVO_PIN 4    // GPIO pin for Servo relay

// ==================== FIREBASE SETUP ====================
FirebaseData firebaseData;
FirebaseData streamMode;
FirebaseData streamLED;
FirebaseData streamServo;

// ==================== VARIABLES ====================
bool manualMode = false;
bool ledState = false;
bool servoState = false;
unsigned long lastCheck = 0;

// ==================== SETUP ====================
void setup() {
  Serial.begin(115200);
  Serial.println("\n\n=== ESP32 Firebase Relay Control ===");
  
  // Initialize relay pins
  pinMode(RELAY_LED_PIN, OUTPUT);
  pinMode(RELAY_SERVO_PIN, OUTPUT);
  digitalWrite(RELAY_LED_PIN, LOW);   // Start with relays OFF
  digitalWrite(RELAY_SERVO_PIN, LOW);
  Serial.println("Relay pins initialized");
  
  // Connect to WiFi
  Serial.print("Connecting to WiFi: ");
  Serial.println(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int wifiAttempts = 0;
  while (WiFi.status() != WL_CONNECTED && wifiAttempts < 20) {
    delay(500);
    Serial.print(".");
    wifiAttempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ WiFi Connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\n❌ WiFi Connection Failed!");
    return;
  }
  
  // Initialize Firebase
  Serial.println("\nInitializing Firebase...");
  Firebase.begin(FIREBASE_HOST, FIREBASE_AUTH);
  Firebase.reconnectWiFi(true);
  
  // Set timeout for Firebase operations
  firebaseData.setBSSLBufferSize(1024, 1024);
  firebaseData.setResponseSize(1024);
  Firebase.setReadTimeout(firebaseData, 1000 * 60);
  Firebase.setwriteSizeLimit(firebaseData, "tiny");
  
  Serial.println("✅ Firebase initialized");
  
  // Set up stream listeners for real-time updates
  setupFirebaseStreams();
  
  Serial.println("\n=== Setup Complete ===");
  Serial.println("Listening for Firebase updates...\n");
}

// ==================== SETUP FIREBASE STREAMS ====================
void setupFirebaseStreams() {
  // Stream for Manual Mode
  if (Firebase.beginStream(streamMode, "/ManualControl/Mode")) {
    Serial.println("✅ Stream: ManualControl/Mode");
    Firebase.setStreamCallback(streamMode, onModeStreamCallback, onStreamTimeoutCallback);
  } else {
    Serial.println("❌ Failed to begin stream: ManualControl/Mode");
    Serial.println(streamMode.errorReason());
  }
  
  // Stream for LED
  if (Firebase.beginStream(streamLED, "/ManualControl/LED")) {
    Serial.println("✅ Stream: ManualControl/LED");
    Firebase.setStreamCallback(streamLED, onLEDStreamCallback, onStreamTimeoutCallback);
  } else {
    Serial.println("❌ Failed to begin stream: ManualControl/LED");
    Serial.println(streamLED.errorReason());
  }
  
  // Stream for Servo
  if (Firebase.beginStream(streamServo, "/ManualControl/Servo")) {
    Serial.println("✅ Stream: ManualControl/Servo");
    Firebase.setStreamCallback(streamServo, onServoStreamCallback, onStreamTimeoutCallback);
  } else {
    Serial.println("❌ Failed to begin stream: ManualControl/Servo");
    Serial.println(streamServo.errorReason());
  }
}

// ==================== STREAM CALLBACKS ====================
void onModeStreamCallback(StreamData data) {
  if (data.dataType() == "boolean") {
    manualMode = data.boolData();
    Serial.print("🔄 Manual Mode: ");
    Serial.println(manualMode ? "ON" : "OFF");
    
    // If manual mode is OFF, turn off all relays
    if (!manualMode) {
      digitalWrite(RELAY_LED_PIN, LOW);
      digitalWrite(RELAY_SERVO_PIN, LOW);
      Serial.println("⚠️ Manual mode OFF - All relays disabled");
    }
  }
}

void onLEDStreamCallback(StreamData data) {
  if (data.dataType() == "boolean") {
    ledState = data.boolData();
    Serial.print("🔄 LED State: ");
    Serial.println(ledState ? "ON" : "OFF");
    
    // Only control relay if manual mode is ON
    if (manualMode) {
      digitalWrite(RELAY_LED_PIN, ledState ? HIGH : LOW);
      Serial.print("✅ Relay LED: ");
      Serial.println(ledState ? "ON" : "OFF");
    } else {
      Serial.println("⚠️ Manual mode OFF - LED relay ignored");
    }
  }
}

void onServoStreamCallback(StreamData data) {
  if (data.dataType() == "boolean") {
    servoState = data.boolData();
    Serial.print("🔄 Servo State: ");
    Serial.println(servoState ? "ON" : "OFF");
    
    // Only control relay if manual mode is ON
    if (manualMode) {
      digitalWrite(RELAY_SERVO_PIN, servoState ? HIGH : LOW);
      Serial.print("✅ Relay Servo: ");
      Serial.println(servoState ? "ON" : "OFF");
    } else {
      Serial.println("⚠️ Manual mode OFF - Servo relay ignored");
    }
  }
}

void onStreamTimeoutCallback(bool timeout) {
  if (timeout) {
    Serial.println("⚠️ Stream timeout, reconnecting...");
    // Reconnect streams
    setupFirebaseStreams();
  }
}

// ==================== MAIN LOOP ====================
void loop() {
  // Keep Firebase connection alive
  if (!Firebase.ready()) {
    Serial.println("⚠️ Firebase not ready, reconnecting...");
    Firebase.begin(FIREBASE_HOST, FIREBASE_AUTH);
    delay(1000);
    setupFirebaseStreams();
  }
  
  // Periodic status check (every 30 seconds)
  if (millis() - lastCheck > 30000) {
    lastCheck = millis();
    Serial.println("\n=== Status Check ===");
    Serial.print("Manual Mode: ");
    Serial.println(manualMode ? "ON" : "OFF");
    Serial.print("LED Relay: ");
    Serial.println(digitalRead(RELAY_LED_PIN) ? "ON" : "OFF");
    Serial.print("Servo Relay: ");
    Serial.println(digitalRead(RELAY_SERVO_PIN) ? "ON" : "OFF");
    Serial.println("==================\n");
  }
  
  delay(100); // Small delay to prevent watchdog issues
}


