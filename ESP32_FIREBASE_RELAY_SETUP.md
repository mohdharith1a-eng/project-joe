# ESP32 Firebase Relay Control Setup

## Firebase Paths Your ESP32 Must Read

Your Flutter app writes to these Firebase paths:

1. **Manual Mode Check:**
   - Path: `ManualControl/Mode`
   - Type: `boolean`
   - Values: `true` (MANUAL mode) or `false` (AUTO mode)
   - **IMPORTANT:** Relays only work when this is `true`

2. **Relay LED Control:**
   - Path: `ManualControl/LED`
   - Type: `boolean`
   - Values: `true` (ON) or `false` (OFF)

3. **Relay Servo Control:**
   - Path: `ManualControl/Servo`
   - Type: `boolean`
   - Values: `true` (ON) or `false` (OFF)

## ESP32 Code Requirements

Your ESP32 code needs to:

1. **Connect to Firebase Realtime Database**
   - Use Firebase Arduino library
   - Connect to: `smart-warehouse-98e22-default-rtdb.asia-southeast1.firebasedatabase.app`

2. **Listen to Firebase Paths**
   - Set up listeners for:
     - `ManualControl/Mode`
     - `ManualControl/LED`
     - `ManualControl/Servo`

3. **Control Relays Based on Values**
   - When `ManualControl/Mode` = `true` AND `ManualControl/LED` = `true` → Turn ON Relay LED
   - When `ManualControl/Mode` = `true` AND `ManualControl/LED` = `false` → Turn OFF Relay LED
   - When `ManualControl/Mode` = `true` AND `ManualControl/Servo` = `true` → Turn ON Relay Servo
   - When `ManualControl/Mode` = `true` AND `ManualControl/Servo` = `false` → Turn OFF Relay Servo

## Example ESP32 Code Structure

```cpp
#include <WiFi.h>
#include <FirebaseESP32.h>

// Firebase configuration
#define FIREBASE_HOST "smart-warehouse-98e22-default-rtdb.asia-southeast1.firebasedatabase.app"
#define FIREBASE_AUTH "YOUR_FIREBASE_AUTH_TOKEN" // Get from Firebase Console

FirebaseData firebaseData;
FirebaseJson json;

// Relay pins
#define RELAY_LED_PIN 2    // Change to your actual pin
#define RELAY_SERVO_PIN 4  // Change to your actual pin

void setup() {
  Serial.begin(115200);
  
  // Initialize relay pins
  pinMode(RELAY_LED_PIN, OUTPUT);
  pinMode(RELAY_SERVO_PIN, OUTPUT);
  digitalWrite(RELAY_LED_PIN, LOW);
  digitalWrite(RELAY_SERVO_PIN, LOW);
  
  // Connect to WiFi
  WiFi.begin("YOUR_WIFI_SSID", "YOUR_WIFI_PASSWORD");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("WiFi connected");
  
  // Initialize Firebase
  Firebase.begin(FIREBASE_HOST, FIREBASE_AUTH);
  Firebase.reconnectWiFi(true);
  
  // Set up stream listeners
  if (!Firebase.beginStream(firebaseData, "/ManualControl/Mode")) {
    Serial.println("Failed to begin stream for Mode");
  }
  
  if (!Firebase.beginStream(firebaseData, "/ManualControl/LED")) {
    Serial.println("Failed to begin stream for LED");
  }
  
  if (!Firebase.beginStream(firebaseData, "/ManualControl/Servo")) {
    Serial.println("Failed to begin stream for Servo");
  }
}

void loop() {
  // Check Manual Mode
  if (Firebase.getBool(firebaseData, "/ManualControl/Mode")) {
    bool manualMode = firebaseData.boolData();
    
    if (manualMode) {
      // Manual mode is ON - check relay controls
      
      // Check LED relay
      if (Firebase.getBool(firebaseData, "/ManualControl/LED")) {
        bool ledState = firebaseData.boolData();
        digitalWrite(RELAY_LED_PIN, ledState ? HIGH : LOW);
        Serial.println("LED Relay: " + String(ledState ? "ON" : "OFF"));
      }
      
      // Check Servo relay
      if (Firebase.getBool(firebaseData, "/ManualControl/Servo")) {
        bool servoState = firebaseData.boolData();
        digitalWrite(RELAY_SERVO_PIN, servoState ? HIGH : LOW);
        Serial.println("Servo Relay: " + String(servoState ? "ON" : "OFF"));
      }
    } else {
      // AUTO mode - turn off relays or use automatic control
      digitalWrite(RELAY_LED_PIN, LOW);
      digitalWrite(RELAY_SERVO_PIN, LOW);
    }
  }
  
  delay(100); // Small delay
}
```

## What I Need From You

Please share:

1. **Your current ESP32/Arduino code** - So I can see what needs to be changed
2. **Which pins your relays are connected to** - So I can update the pin numbers
3. **Your WiFi credentials** (or I can use placeholders)
4. **Your Firebase Auth token** - You can get this from Firebase Console → Project Settings → Service Accounts

## Quick Checklist

- [ ] ESP32 is connected to WiFi
- [ ] ESP32 is connected to Firebase
- [ ] ESP32 is listening to `ManualControl/Mode`
- [ ] ESP32 is listening to `ManualControl/LED`
- [ ] ESP32 is listening to `ManualControl/Servo`
- [ ] Relays only activate when `ManualControl/Mode` = `true`
- [ ] Relay pins are correctly defined
- [ ] Firebase paths match exactly (case-sensitive!)

## Testing Steps

1. Open Flutter app
2. Enable MANUAL mode (toggle switch at top)
3. Press "TURN ON" for Relay LED
4. Check ESP32 Serial Monitor - should see "LED Relay: ON"
5. Check if physical relay activates


