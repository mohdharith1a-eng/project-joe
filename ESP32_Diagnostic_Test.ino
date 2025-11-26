/*
 * ESP32 Relay Diagnostic Test
 * Use this to test if your relays work independently of Firebase
 * Upload this code and open Serial Monitor to see the test results
 */

// ========== CONFIGURATION ==========
#define PIN_RELAY_LED 27      // CHANGE TO YOUR ACTUAL PIN
#define PIN_RELAY_SERVO 26    // CHANGE TO YOUR ACTUAL PIN

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n\n=== RELAY DIAGNOSTIC TEST ===");
  Serial.println("This will test your relays directly");
  Serial.println("Watch your physical relays - they should click ON and OFF\n");
  
  // Initialize pins
  pinMode(PIN_RELAY_LED, OUTPUT);
  pinMode(PIN_RELAY_SERVO, OUTPUT);
  
  // Start with relays OFF
  digitalWrite(PIN_RELAY_LED, HIGH);
  digitalWrite(PIN_RELAY_SERVO, HIGH);
  Serial.println("Relays initialized (OFF)");
  delay(2000);
}

void loop() {
  Serial.println("\n--- Test Cycle Starting ---");
  
  // Test LED Relay
  Serial.println("Testing LED Relay (Pin 27)...");
  Serial.println("  Turning ON (LOW)...");
  digitalWrite(PIN_RELAY_LED, LOW);
  Serial.print("  Pin State: ");
  Serial.println(digitalRead(PIN_RELAY_LED) == LOW ? "LOW (ON)" : "HIGH (OFF)");
  Serial.println("  → Check if LED relay clicks ON");
  delay(3000);
  
  Serial.println("  Turning OFF (HIGH)...");
  digitalWrite(PIN_RELAY_LED, HIGH);
  Serial.print("  Pin State: ");
  Serial.println(digitalRead(PIN_RELAY_LED) == LOW ? "LOW (ON)" : "HIGH (OFF)");
  Serial.println("  → Check if LED relay clicks OFF");
  delay(3000);
  
  // Test Servo Relay
  Serial.println("\nTesting Servo Relay (Pin 26)...");
  Serial.println("  Turning ON (LOW)...");
  digitalWrite(PIN_RELAY_SERVO, LOW);
  Serial.print("  Pin State: ");
  Serial.println(digitalRead(PIN_RELAY_SERVO) == LOW ? "LOW (ON)" : "HIGH (OFF)");
  Serial.println("  → Check if Servo relay clicks ON");
  delay(3000);
  
  Serial.println("  Turning OFF (HIGH)...");
  digitalWrite(PIN_RELAY_SERVO, HIGH);
  Serial.print("  Pin State: ");
  Serial.println(digitalRead(PIN_RELAY_SERVO) == LOW ? "LOW (ON)" : "HIGH (OFF)");
  Serial.println("  → Check if Servo relay clicks OFF");
  delay(3000);
  
  Serial.println("\n--- Test Cycle Complete ---");
  Serial.println("If relays don't click, check:");
  Serial.println("  1. Pin numbers are correct");
  Serial.println("  2. Relay wiring (power, ground, signal)");
  Serial.println("  3. Relay module power supply");
  Serial.println("  4. Try swapping LOW/HIGH if relay is ACTIVE HIGH\n");
  
  delay(5000); // Wait 5 seconds before next cycle
}


