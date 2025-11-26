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

// Manual override
bool manualMode = false;
bool manualLedState = false;
bool manualServoState = false;

// Previous values to detect changes
bool prevManualMode = false;
bool prevManualLedState = false;
bool prevManualServoState = false;

// Timing
unsigned long lastManualCheck = 0;
unsigned long lastSensorUpload = 0;
const unsigned long MANUAL_CHECK_INTERVAL = 500;  // Check every 500ms for fast response
const unsigned long SENSOR_UPLOAD_INTERVAL = 2000; // Upload sensors every 2s

// ==========================================
// MANUAL CONTROL FUNCTION (IMPROVED WITH DEBUGGING)
// ==========================================
void checkManualControl() {
  // Read Manual Mode with detailed debugging
  if (Firebase.RTDB.getBool(&fbdo, "/ManualControl/Mode")) {
    Serial.print("📖 Read from Firebase - DataType: ");
    Serial.print(fbdo.dataType());
    Serial.print(", Value: ");
    
    // Handle both "bool" and "boolean" data types
    if (fbdo.dataType() == "bool" || fbdo.dataType() == "boolean") {
      bool readValue = fbdo.boolData();
      Serial.println(readValue ? "true" : "false");
      
      // Always update and print (for debugging)
      if (readValue != manualMode) {
        Serial.print("🔄 Manual Mode CHANGED: ");
        Serial.print(manualMode ? "ON" : "OFF");
        Serial.print(" → ");
        Serial.println(readValue ? "ON" : "OFF");
      } else {
        // Print current status every check (for debugging)
        Serial.print("ℹ️ Manual Mode: ");
        Serial.println(manualMode ? "ON" : "OFF");
      }
      
      manualMode = readValue;
      prevManualMode = manualMode;
    } else {
      Serial.print("⚠️ Wrong data type! Got: ");
      Serial.println(fbdo.dataType());
      Serial.print("   Raw value: ");
      Serial.println(fbdo.stringData());
      
      // Try to parse as string and convert
      String strVal = fbdo.stringData();
      strVal.toLowerCase();
      if (strVal == "true" || strVal == "1") {
        Serial.println("   → Parsed as: true");
        manualMode = true;
        prevManualMode = true;
      } else if (strVal == "false" || strVal == "0") {
        Serial.println("   → Parsed as: false");
        manualMode = false;
        prevManualMode = false;
      }
    }
  } else {
    Serial.print("❌ Failed to read Mode from Firebase!");
    Serial.print(" Error: ");
    Serial.println(fbdo.errorReason());
    Serial.print(" Error Code: ");
    Serial.println(fbdo.errorCode());
  }

  // Only check relay controls if manual mode is ON
  if (!manualMode) {
    Serial.println("⚠️ Manual Mode is OFF - Skipping relay control");
    return;  // AUTO mode: ignore manual toggles
  }

  // Manual LED - Read with error handling
  if (Firebase.RTDB.getBool(&fbdo, "/ManualControl/LED")) {
    if (fbdo.dataType() == "bool" || fbdo.dataType() == "boolean") {
      manualLedState = fbdo.boolData();
      
      // Only update if value changed
      if (manualLedState != prevManualLedState) {
        Serial.print("🔄 LED Command: ");
        Serial.println(manualLedState ? "ON" : "OFF");
        
        // Relay is ACTIVE LOW (LOW = ON, HIGH = OFF)
        digitalWrite(PIN_RELAY_LED, manualLedState ? LOW : HIGH);
        ledState = manualLedState ? "MANUAL ON" : "MANUAL OFF";
        
        Serial.print("✅ Relay LED: ");
        Serial.println(manualLedState ? "ON" : "OFF");
        Serial.print("   Pin State: ");
        Serial.println(digitalRead(PIN_RELAY_LED) == LOW ? "LOW (ON)" : "HIGH (OFF)");
        
        prevManualLedState = manualLedState;
      }
    }
  } else {
    Serial.print("❌ Failed to read LED: ");
    Serial.println(fbdo.errorReason());
  }

  // Manual Servo - Read with error handling
  if (Firebase.RTDB.getBool(&fbdo, "/ManualControl/Servo")) {
    if (fbdo.dataType() == "bool" || fbdo.dataType() == "boolean") {
      manualServoState = fbdo.boolData();
      
      // Only update if value changed
      if (manualServoState != prevManualServoState) {
        Serial.print("🔄 Servo Command: ");
        Serial.println(manualServoState ? "ON" : "OFF");
        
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
        
        prevManualServoState = manualServoState;
      }
    }
  } else {
    Serial.print("❌ Failed to read Servo: ");
    Serial.println(fbdo.errorReason());
  }
}

// ==========================================
// SETUP
// ==========================================
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n\n=== ESP32 Smart Warehouse System ===");
  Serial.println("Version: Enhanced Debugging\n");
  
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
  Serial.print("⏳ Waiting for Firebase");
  int firebaseAttempts = 0;
  while (!Firebase.ready() && firebaseAttempts < 10) {
    Serial.print(".");
    delay(500);
    firebaseAttempts++;
  }
  
  if (Firebase.ready()) {
    Serial.println("\n✅ Firebase Ready!");
    
    // Read initial values
    Serial.println("📖 Reading initial Firebase values...");
    checkManualControl();
  } else {
    Serial.println("\n❌ Firebase Not Ready!");
  }
  
  Serial.println("\n=== Setup Complete ===");
  Serial.println("System running...\n");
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
  
  // Check manual control frequently for fast response
  if (millis() - lastManualCheck >= MANUAL_CHECK_INTERVAL) {
    lastManualCheck = millis();
    checkManualControl();
  }
  
  // Force read every 5 seconds for debugging
  static unsigned long lastForceRead = 0;
  if (millis() - lastForceRead > 5000) {
    lastForceRead = millis();
    Serial.println("\n=== FORCE READ DEBUG ===");
    
    // Try reading with full path
    if (Firebase.RTDB.get(&fbdo, "/ManualControl/Mode")) {
      Serial.print("✅ Read successful - Path: ");
      Serial.println(fbdo.dataPath());
      Serial.print("   DataType: ");
      Serial.println(fbdo.dataType());
      Serial.print("   Value: ");
      
      if (fbdo.dataType() == "boolean" || fbdo.dataType() == "bool") {
        bool val = fbdo.boolData();
        Serial.println(val ? "true" : "false");
        Serial.print("   Current manualMode variable: ");
        Serial.println(manualMode ? "true" : "false");
        
        if (val != manualMode) {
          Serial.println("⚠️ MISMATCH DETECTED! Updating...");
          manualMode = val;
          prevManualMode = manualMode;
          Serial.print("   Updated to: ");
          Serial.println(manualMode ? "ON" : "OFF");
        } else {
          Serial.println("✅ Values match");
        }
      } else {
        Serial.print("   Raw: ");
        Serial.println(fbdo.stringData());
        
        // Try to parse
        String strVal = fbdo.stringData();
        strVal.toLowerCase();
        bool parsedVal = (strVal == "true" || strVal == "1");
        Serial.print("   Parsed as: ");
        Serial.println(parsedVal ? "true" : "false");
        
        if (parsedVal != manualMode) {
          Serial.println("⚠️ MISMATCH! Updating from parsed value...");
          manualMode = parsedVal;
          prevManualMode = manualMode;
        }
      }
    } else {
      Serial.print("❌ Read failed - Error: ");
      Serial.println(fbdo.errorReason());
      Serial.print("   Error Code: ");
      Serial.println(fbdo.errorCode());
    }
    Serial.println("=======================\n");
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
  if (millis() - lastSensorUpload >= SENSOR_UPLOAD_INTERVAL) {
    lastSensorUpload = millis();
    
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
      Serial.print("LED Relay Pin: ");
      Serial.println(digitalRead(PIN_RELAY_LED) == LOW ? "LOW (ON)" : "HIGH (OFF)");
      Serial.print("Servo Relay Pin: ");
      Serial.println(digitalRead(PIN_RELAY_SERVO) == LOW ? "LOW (ON)" : "HIGH (OFF)");
      Serial.print("LED State: ");
      Serial.println(ledState);
      Serial.print("Servo State: ");
      Serial.println(servoState);
      Serial.println("==============\n");
    }
  }
  
  delay(50); // Small delay
}


