#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <DHT.h>
#include <ESP32Servo.h>

// Helper files for Firebase
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

// ========== USER CONFIG ==========
#define WIFI_SSID "Alang2510"
#define WIFI_PASSWORD "12345678"
#define API_KEY "AIzaSyD9dv-YA8ZzRNkNylutFtg91Y2MIQ4aDGU"
#define DATABASE_URL "https://smart-warehouse-98e22-default-rtdb.asia-southeast1.firebasedatabase.app"

// Pin Definitions
#define PIN_MQ5 34
#define PIN_DHT 4
#define PIN_TRIG 5
#define PIN_ECHO 18
#define PIN_SERVO_SIGNAL 13
#define PIN_RELAY_SERVO 26
#define PIN_RELAY_LED 27

// Thresholds
const int GAS_THRESHOLD = 500;
const int DIST_THRESHOLD = 10;

// Objects
#define DHTTYPE DHT11
DHT dht(PIN_DHT, DHTTYPE);
Servo myServo;

// Firebase
FirebaseData fbdo;
FirebaseData streamMode;
FirebaseData streamLED;
FirebaseData streamServo;
FirebaseAuth auth;
FirebaseConfig config;
bool signupOK = false;

// Sensor Variables
long duration;
int distanceCm;
int gasValue;
float temperature;
float humidity;

// Actuator Status
String servoState = "OFF";
String ledState = "OFF";

// Manual override - with initial values
bool manualMode = false;
bool manualLedState = false;
bool manualServoState = false;

// Stream callback flags
bool streamModeReady = false;
bool streamLEDReady = false;
bool streamServoReady = false;

// ==========================================
// FIREBASE STREAM CALLBACKS
// ==========================================
void streamModeCallback(FirebaseStream data) {
  Serial.println("Stream Mode Data available");
  Serial.println(data.streamPath());
  Serial.println(data.dataPath());
  Serial.println(data.dataType());
  
  if (data.dataType() == "boolean") {
    manualMode = data.boolData();
    Serial.print("🔄 Manual Mode: ");
    Serial.println(manualMode ? "ON" : "OFF");
    
    // If manual mode turns OFF, disable manual controls
    if (!manualMode) {
      Serial.println("⚠️ Manual mode OFF - returning to AUTO");
    }
  }
}

void streamLEDCallback(FirebaseStream data) {
  Serial.println("Stream LED Data available");
  Serial.println(data.streamPath());
  Serial.println(data.dataPath());
  Serial.println(data.dataType());
  
  if (data.dataType() == "boolean") {
    manualLedState = data.boolData();
    Serial.print("🔄 LED Command: ");
    Serial.println(manualLedState ? "ON" : "OFF");
    
    if (manualMode) {
      // Relay is ACTIVE LOW (LOW = ON, HIGH = OFF)
      digitalWrite(PIN_RELAY_LED, manualLedState ? LOW : HIGH);
      ledState = manualLedState ? "MANUAL ON" : "MANUAL OFF";
      Serial.print("✅ Relay LED: ");
      Serial.println(manualLedState ? "ON" : "OFF");
    } else {
      Serial.println("⚠️ Manual mode OFF - LED command ignored");
    }
  }
}

void streamServoCallback(FirebaseStream data) {
  Serial.println("Stream Servo Data available");
  Serial.println(data.streamPath());
  Serial.println(data.dataPath());
  Serial.println(data.dataType());
  
  if (data.dataType() == "boolean") {
    manualServoState = data.boolData();
    Serial.print("🔄 Servo Command: ");
    Serial.println(manualServoState ? "ON" : "OFF");
    
    if (manualMode) {
      if (manualServoState) {
        digitalWrite(PIN_RELAY_SERVO, LOW);  // Relay ON
        delay(100);
        myServo.write(90);
        servoState = "MANUAL ON";
        Serial.println("✅ Servo: ON (90 degrees)");
      } else {
        myServo.write(0);
        delay(500);
        digitalWrite(PIN_RELAY_SERVO, HIGH);  // Relay OFF
        servoState = "MANUAL OFF";
        Serial.println("✅ Servo: OFF (0 degrees)");
      }
    } else {
      Serial.println("⚠️ Manual mode OFF - Servo command ignored");
    }
  }
}

void streamTimeoutCallback(bool timeout) {
  if (timeout) {
    Serial.println("⚠️ Stream timeout - reconnecting...");
  }
}

// ==========================================
// SETUP FIREBASE STREAMS
// ==========================================
void setupFirebaseStreams() {
  Serial.println("\n=== Setting up Firebase Streams ===");
  
  // Stream for Manual Mode
  if (Firebase.RTDB.beginStream(&streamMode, "/ManualControl/Mode")) {
    Firebase.RTDB.setStreamCallback(&streamMode, streamModeCallback, streamTimeoutCallback);
    streamModeReady = true;
    Serial.println("✅ Stream: ManualControl/Mode");
  } else {
    Serial.print("❌ Failed to begin stream Mode: ");
    Serial.println(streamMode.errorReason());
  }
  
  // Stream for LED
  if (Firebase.RTDB.beginStream(&streamLED, "/ManualControl/LED")) {
    Firebase.RTDB.setStreamCallback(&streamLED, streamLEDCallback, streamTimeoutCallback);
    streamLEDReady = true;
    Serial.println("✅ Stream: ManualControl/LED");
  } else {
    Serial.print("❌ Failed to begin stream LED: ");
    Serial.println(streamLED.errorReason());
  }
  
  // Stream for Servo
  if (Firebase.RTDB.beginStream(&streamServo, "/ManualControl/Servo")) {
    Firebase.RTDB.setStreamCallback(&streamServo, streamServoCallback, streamTimeoutCallback);
    streamServoReady = true;
    Serial.println("✅ Stream: ManualControl/Servo");
  } else {
    Serial.print("❌ Failed to begin stream Servo: ");
    Serial.println(streamServo.errorReason());
  }
  
  Serial.println("=== Stream Setup Complete ===\n");
}

// ==========================================
// SETUP
// ==========================================
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n\n=== ESP32 Smart Warehouse System ===");
  
  // Pins
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_MQ5, INPUT);
  pinMode(PIN_RELAY_SERVO, OUTPUT);
  pinMode(PIN_RELAY_LED, OUTPUT);
  
  // Start with relays OFF (HIGH = OFF for active LOW relays)
  digitalWrite(PIN_RELAY_SERVO, HIGH);
  digitalWrite(PIN_RELAY_LED, HIGH);
  Serial.println("✅ Relay pins initialized (OFF)");
  
  // DHT
  dht.begin();
  Serial.println("✅ DHT sensor initialized");
  
  // Servo
  myServo.setPeriodHertz(50);
  myServo.attach(PIN_SERVO_SIGNAL, 500, 2400);
  myServo.write(0);
  Serial.println("✅ Servo initialized (0 degrees)");
  
  // WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("📡 Connecting to WiFi: ");
  Serial.print(WIFI_SSID);
  
  int wifiAttempts = 0;
  while (WiFi.status() != WL_CONNECTED && wifiAttempts < 30) {
    Serial.print(".");
    delay(300);
    wifiAttempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ WiFi Connected!");
    Serial.print("   IP Address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\n❌ WiFi Connection Failed!");
    return;
  }
  
  // Firebase
  Serial.println("\n🔥 Initializing Firebase...");
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  
  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("✅ Firebase Auth OK");
    signupOK = true;
  } else {
    Serial.print("❌ Firebase Auth Failed: ");
    Serial.println(config.signer.signupError.message.c_str());
  }
  
  config.token_status_callback = tokenStatusCallback;
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  
  // Wait for Firebase to be ready
  int firebaseAttempts = 0;
  while (!Firebase.ready() && firebaseAttempts < 10) {
    Serial.print(".");
    delay(500);
    firebaseAttempts++;
  }
  
  if (Firebase.ready()) {
    Serial.println("\n✅ Firebase Ready!");
    
    // Setup streams for real-time updates
    setupFirebaseStreams();
    
    // Initial read of current values (fallback if streams fail)
    readInitialValues();
  } else {
    Serial.println("\n❌ Firebase Not Ready!");
  }
  
  Serial.println("\n=== Setup Complete ===\n");
}

// ==========================================
// READ INITIAL VALUES (FALLBACK)
// ==========================================
void readInitialValues() {
  Serial.println("📖 Reading initial Firebase values...");
  
  // Read Manual Mode
  if (Firebase.RTDB.getBool(&fbdo, "/ManualControl/Mode")) {
    if (fbdo.dataType() == "bool") {
      manualMode = fbdo.boolData();
      Serial.print("   Manual Mode: ");
      Serial.println(manualMode ? "ON" : "OFF");
    }
  }
  
  // Read LED state
  if (Firebase.RTDB.getBool(&fbdo, "/ManualControl/LED")) {
    if (fbdo.dataType() == "bool") {
      manualLedState = fbdo.boolData();
      Serial.print("   LED State: ");
      Serial.println(manualLedState ? "ON" : "OFF");
      if (manualMode) {
        digitalWrite(PIN_RELAY_LED, manualLedState ? LOW : HIGH);
      }
    }
  }
  
  // Read Servo state
  if (Firebase.RTDB.getBool(&fbdo, "/ManualControl/Servo")) {
    if (fbdo.dataType() == "bool") {
      manualServoState = fbdo.boolData();
      Serial.print("   Servo State: ");
      Serial.println(manualServoState ? "ON" : "OFF");
      if (manualMode) {
        if (manualServoState) {
          digitalWrite(PIN_RELAY_SERVO, LOW);
          myServo.write(90);
        } else {
          myServo.write(0);
          digitalWrite(PIN_RELAY_SERVO, HIGH);
        }
      }
    }
  }
  
  Serial.println("✅ Initial values read\n");
}

// ==========================================
// LOOP
// ==========================================
void loop() {
  if (!Firebase.ready() || !signupOK) {
    Serial.println("⚠️ Firebase not ready, waiting...");
    delay(1000);
    return;
  }
  
  // Keep streams alive (they auto-reconnect, but we check status)
  if (!streamModeReady || !streamLEDReady || !streamServoReady) {
    static unsigned long lastStreamCheck = 0;
    if (millis() - lastStreamCheck > 5000) {
      lastStreamCheck = millis();
      Serial.println("🔄 Reconnecting streams...");
      setupFirebaseStreams();
    }
  }
  
  // Sensor Readings
  gasValue = analogRead(PIN_MQ5);
  temperature = dht.readTemperature();
  humidity = dht.readHumidity();
  
  // Ultrasonic
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  duration = pulseIn(PIN_ECHO, HIGH);
  distanceCm = duration * 0.034 / 2;
  
  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("⚠️ DHT Error");
    return;
  }
  
  // Alerts
  bool distAlert = (distanceCm < DIST_THRESHOLD && distanceCm > 0);
  bool gasAlert = (gasValue > GAS_THRESHOLD);
  
  // AUTO control (only if manualMode = false)
  if (!manualMode) {
    // Servo
    if (distAlert) {
      digitalWrite(PIN_RELAY_SERVO, LOW);
      delay(100);
      myServo.write(90);
      servoState = "ON (Ultrasonic)";
    } else {
      myServo.write(0);
      delay(500);
      digitalWrite(PIN_RELAY_SERVO, HIGH);
      servoState = "OFF";
    }
    
    // LED
    if (gasAlert) {
      digitalWrite(PIN_RELAY_LED, LOW);
      ledState = "ON (Gas)";
    } else {
      digitalWrite(PIN_RELAY_LED, HIGH);
      ledState = "OFF";
    }
  }
  
  // Firebase Upload every 2s
  static unsigned long lastUpload = 0;
  if (millis() - lastUpload > 2000) {
    lastUpload = millis();
    
    Firebase.RTDB.setDouble(&fbdo, "/SensorData/Temperature", temperature);
    Firebase.RTDB.setDouble(&fbdo, "/SensorData/Humidity", humidity);
    Firebase.RTDB.setInt(&fbdo, "/SensorData/GasLevel", gasValue);
    Firebase.RTDB.setInt(&fbdo, "/SensorData/Distance", distanceCm);
    Firebase.RTDB.setString(&fbdo, "/ActuatorStatus/Servo", servoState);
    Firebase.RTDB.setString(&fbdo, "/ActuatorStatus/LED", ledState);
    
    String status = "SAFE";
    if (gasAlert) status = "GAS ALERT!";
    else if (distAlert) status = "DIST ALERT!";
    
    Firebase.RTDB.setString(&fbdo, "/SensorData/SystemStatus", status);
    
    // Debug output every 10 seconds
    static unsigned long lastDebug = 0;
    if (millis() - lastDebug > 10000) {
      lastDebug = millis();
      Serial.println("\n=== Status ===");
      Serial.print("Manual Mode: ");
      Serial.println(manualMode ? "ON" : "OFF");
      Serial.print("LED Relay: ");
      Serial.println(digitalRead(PIN_RELAY_LED) == LOW ? "ON" : "OFF");
      Serial.print("Servo Relay: ");
      Serial.println(digitalRead(PIN_RELAY_SERVO) == LOW ? "ON" : "OFF");
      Serial.println("==============\n");
    }
  }
  
  delay(200);
}

