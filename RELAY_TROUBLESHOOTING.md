# Relay Not Reacting - Complete Troubleshooting Guide

## Step-by-Step Debugging

### Step 1: Verify Flutter App is Writing to Firebase ✅

1. **Open your Flutter app**
2. **Enable MANUAL Mode** (toggle switch at top)
3. **Press "TURN ON" for Relay LED**
4. **Check Flutter Console/Logs** - You should see:
   ```
   🔄 Writing to Firebase:
      Path: ManualControl/LED
      Value: true
   ✅ Written to ManualControl/LED
   📡 Firebase write completed
   ```

5. **Check Firebase Console**:
   - Go to: https://console.firebase.google.com/
   - Select your project: `smart-warehouse-98e22`
   - Go to: **Realtime Database**
   - Check these paths:
     - `ManualControl/Mode` should be `true`
     - `ManualControl/LED` should be `true` (when you press ON)
     - `ManualControl/Servo` should be `true` (when you press ON)

**If Firebase shows the values correctly → Flutter app is working! ✅**
**If Firebase doesn't update → Problem is in Flutter app ❌**

---

### Step 2: Verify ESP32 is Reading from Firebase ✅

1. **Open ESP32 Serial Monitor** (115200 baud)
2. **Look for these messages when you press button**:
   ```
   🔄 LED Command: ON
   ✅ Relay LED: ON
      Pin State: LOW (ON)
   ```

3. **If you see errors**:
   ```
   ❌ Failed to read LED: [error message]
   ```
   → ESP32 can't read from Firebase

4. **If you see nothing**:
   → ESP32 is not detecting the change

---

### Step 3: Check Manual Mode Status 🔴

**CRITICAL:** Relays ONLY work when Manual Mode is ON!

1. **In Flutter app**: Make sure "System Mode" shows **"MANUAL"** (red)
2. **In ESP32 Serial Monitor**: Look for:
   ```
   Manual Mode: ON
   ```
   NOT:
   ```
   Manual Mode: OFF  ← This is the problem!
   ```

**If Manual Mode is OFF:**
- Toggle the switch in Flutter app
- Check Firebase Console → `ManualControl/Mode` should be `true`
- Check ESP32 Serial Monitor → Should show `Manual Mode: ON`

---

### Step 4: Verify Relay Pins and Wiring 🔌

**Check your ESP32 code** - Make sure these match your actual wiring:

```cpp
#define PIN_RELAY_LED 27      // ← Is this your actual pin?
#define PIN_RELAY_SERVO 26    // ← Is this your actual pin?
```

**Test the pins directly:**
1. Add this test code to your ESP32:
```cpp
void testRelays() {
  Serial.println("Testing Relay LED Pin 27...");
  digitalWrite(PIN_RELAY_LED, LOW);  // Should turn ON
  delay(2000);
  digitalWrite(PIN_RELAY_LED, HIGH); // Should turn OFF
  delay(2000);
  
  Serial.println("Testing Relay Servo Pin 26...");
  digitalWrite(PIN_RELAY_SERVO, LOW);  // Should turn ON
  delay(2000);
  digitalWrite(PIN_RELAY_SERVO, HIGH); // Should turn OFF
  delay(2000);
}
```

2. Call `testRelays()` in `setup()` to verify physical relays work

---

### Step 5: Check Relay Type (Active LOW vs Active HIGH) ⚡

**Most relay modules are ACTIVE LOW:**
- `LOW` = Relay ON
- `HIGH` = Relay OFF

**Your code uses ACTIVE LOW** (correct for most modules):
```cpp
digitalWrite(PIN_RELAY_LED, manualLedState ? LOW : HIGH);
// If manualLedState = true → LOW (ON)
// If manualLedState = false → HIGH (OFF)
```

**If your relay is ACTIVE HIGH** (uncommon), change to:
```cpp
digitalWrite(PIN_RELAY_LED, manualLedState ? HIGH : LOW);
```

---

### Step 6: Complete Debugging Checklist ✅

Check each item:

- [ ] **Flutter app writes to Firebase** (check Firebase Console)
- [ ] **Manual Mode is ON** (check Flutter app and ESP32 Serial Monitor)
- [ ] **ESP32 reads from Firebase** (check Serial Monitor for "🔄 LED Command")
- [ ] **ESP32 updates relay pin** (check Serial Monitor for "Pin State: LOW (ON)")
- [ ] **Relay pins are correct** (verify in ESP32 code)
- [ ] **Physical relay is wired correctly** (test with direct pin control)
- [ ] **Relay module power is connected** (5V/12V depending on relay)
- [ ] **WiFi is connected** (ESP32 Serial Monitor shows "WiFi Connected")
- [ ] **Firebase is connected** (ESP32 Serial Monitor shows "Firebase Ready")

---

## Quick Test Procedure

### Test 1: Flutter → Firebase
1. Open Flutter app
2. Enable MANUAL mode
3. Press "TURN ON" for Relay LED
4. **Check Firebase Console** → `ManualControl/LED` should be `true`
5. **Result**: ✅ If true appears → Flutter works!

### Test 2: Firebase → ESP32
1. Keep Firebase Console open
2. Watch ESP32 Serial Monitor
3. In Flutter app, press "TURN ON" for Relay LED
4. **Check Serial Monitor** → Should see "🔄 LED Command: ON" within 500ms
5. **Result**: ✅ If message appears → ESP32 is reading!

### Test 3: ESP32 → Relay
1. Watch ESP32 Serial Monitor
2. When you see "✅ Relay LED: ON"
3. Check "Pin State: LOW (ON)"
4. **Physically check relay** → Should click/activate
5. **Result**: ✅ If relay clicks → Wiring works!

---

## Common Issues & Solutions

### Issue 1: Manual Mode Always OFF
**Symptom**: ESP32 Serial Monitor shows "Manual Mode: OFF"
**Solution**: 
- Toggle the switch in Flutter app
- Check Firebase Console → `ManualControl/Mode` should be `true`
- ESP32 should detect change within 500ms

### Issue 2: ESP32 Not Reading Firebase
**Symptom**: No messages in Serial Monitor when pressing buttons
**Solution**:
- Check WiFi connection
- Check Firebase connection
- Verify API_KEY and DATABASE_URL in ESP32 code
- Check Firebase Console for errors

### Issue 3: ESP32 Reads But Relay Doesn't React
**Symptom**: Serial Monitor shows "✅ Relay LED: ON" but relay doesn't click
**Solution**:
- Check relay pin number (might be wrong)
- Check relay wiring (power, ground, signal)
- Test relay directly with pin control
- Check if relay is ACTIVE HIGH instead of ACTIVE LOW

### Issue 4: Flutter App Shows Error
**Symptom**: Error message when pressing button
**Solution**:
- Check Firebase initialization
- Check internet connection
- Restart app completely (not hot reload)

---

## Still Not Working?

**Share these details:**

1. **Flutter Console Output** (when you press button)
2. **ESP32 Serial Monitor Output** (when you press button)
3. **Firebase Console Screenshot** (showing ManualControl node)
4. **Your relay pin numbers** (from ESP32 code)
5. **Relay module type** (active LOW or active HIGH)

This will help identify the exact issue!


