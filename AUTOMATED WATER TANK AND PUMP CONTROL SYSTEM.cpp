// ============================================================
// PROJECT 3: Smart Water Tank Level Monitor & Pump Controller
// ============================================================

// LIBRARY IMPORTS
// These are pre-written code packages that handle complex tasks
#include <Wire.h>           // Enables I2C communication (for LCD)
#include <LiquidCrystal_I2C.h> // Handles all LCD commands for us

// ============================================================
// LCD SETUP
// LiquidCrystal_I2C(address, columns, rows)
// 0x27 = I2C address of your LCD module (try 0x3F if 0x27 doesn't work)
// 16   = 16 characters per row
// 2    = 2 rows total
// ============================================================
LiquidCrystal_I2C lcd(0x20, 16, 2);

// ============================================================
// PIN DEFINITIONS
// Using named constants makes code readable and easy to change
// ============================================================
const int TRIG_PIN    = 9;   // Ultrasonic sensor TRIGGER output
const int ECHO_PIN    = 10;  // Ultrasonic sensor ECHO input
const int RELAY_PIN   = 7;   // Relay control (pump on/off)
const int LED_GREEN   = 2;   // Green LED (Normal level)
const int LED_YELLOW  = 3;   // Yellow LED (Low level)
const int LED_RED     = 4;   // Red LED (Critical level)
const int BUZZER_PIN  = 8;   // Alert buzzer

// ============================================================
// TANK CONFIGURATION
// Change these values to match YOUR physical tank
// All values in centimeters, measured from sensor to water
// ============================================================
const int TANK_HEIGHT    = 30; // Distance from sensor to EMPTY tank bottom
const int LEVEL_LOW      = 20; // Distance at which LOW warning triggers
const int LEVEL_CRITICAL = 25; // Distance at which CRITICAL alert triggers
// NOTE: Larger distance = less water (sensor is at top, water below)

// ============================================================
// SETUP FUNCTION
// Runs ONCE when Arduino powers on or resets
// ============================================================
void setup() {
  
  // Start serial monitor (for debugging via USB — 9600 bits per second)
  Serial.begin(9600);
  
  // Configure each pin as either INPUT or OUTPUT
  pinMode(TRIG_PIN, OUTPUT);   // Arduino SENDS signal to sensor
  pinMode(ECHO_PIN, INPUT);    // Arduino RECEIVES signal from sensor
  pinMode(RELAY_PIN, OUTPUT);  // Arduino SENDS signal to relay
  pinMode(LED_GREEN, OUTPUT);  // Arduino SENDS power to LED
  pinMode(LED_YELLOW, OUTPUT); // Arduino SENDS power to LED
  pinMode(LED_RED, OUTPUT);    // Arduino SENDS power to LED
  pinMode(BUZZER_PIN, OUTPUT); // Arduino SENDS power to buzzer
  
  // SAFE STARTUP STATE
  // Turn pump OFF at startup (relay inactive)
  // Most relay modules: LOW = relay OFF, HIGH = relay ON
  // (Some modules are inverted — check yours!)
  digitalWrite(RELAY_PIN, LOW);
  
  // Turn all LEDs off at startup
  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_YELLOW, LOW);
  digitalWrite(LED_RED, LOW);
  
  // Silence buzzer at startup
  digitalWrite(BUZZER_PIN, LOW);
  
  // INITIALIZE LCD
  lcd.init();          // Start I2C communication with LCD
  lcd.backlight();     // Turn on the backlight so you can read it
  
  // Display startup message for 2 seconds
  lcd.setCursor(0, 0); // Column 0, Row 0 (top-left)
  lcd.print("Water Monitor");
  lcd.setCursor(0, 1); // Column 0, Row 1 (bottom row)
  lcd.print("Initializing...");
  delay(2000);         // Wait 2000 milliseconds = 2 seconds
  lcd.clear();         // Wipe the screen clean
}

// ============================================================
// MEASURE DISTANCE FUNCTION
// Returns the distance in centimeters from sensor to water
// ============================================================
float measureDistance() {
  
  // STEP 1: Ensure TRIG is LOW before we start
  // This clears any leftover signal
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2); // Wait 2 microseconds to settle
  
  // STEP 2: Send a 10-microsecond HIGH pulse to TRIG
  // This tells the sensor to fire a sound burst
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);  // Keep HIGH for exactly 10 microseconds
  digitalWrite(TRIG_PIN, LOW); // Pull back LOW — pulse is complete
  
  // STEP 3: Measure how long ECHO pin stays HIGH
  // pulseIn() waits for the pin to go HIGH, then times how long it stays HIGH
  // Returns time in MICROSECONDS
  // 30000 = timeout (30ms) — if no echo received, return 0
  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  
  // STEP 4: Convert time to distance
  // Speed of sound = 343 m/s = 0.0343 cm/microsecond
  // Distance = (duration × 0.0343) ÷ 2
  // The ÷2 is because sound travels TO the water AND BACK
  float distance = (duration * 0.0343) / 2.0;
  
  return distance;
}

// ============================================================
// MAIN LOOP FUNCTION  
// Runs FOREVER, repeating over and over after setup() finishes
// ============================================================
void loop() {
  // ---- STEP 1: GET WATER LEVEL MEASUREMENT ----
  float distance = measureDistance();
  
  int waterLevel = map(distance, TANK_HEIGHT, 0, 0, 100);
  waterLevel = constrain(waterLevel, 0, 100); 

  // ---- STEP 2: PRINT TO SERIAL MONITOR ----
  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.print(" cm | Level: ");
  Serial.println(waterLevel);
  
  // ---- STEP 3: UPDATE LCD TOP ROW ----
  lcd.setCursor(0, 0);
  lcd.print("Level: ");
  lcd.print(waterLevel);
  lcd.print("%    "); // 4 spaces to clear old numbers (e.g., from 100 to 99)
  
  // ---- STEP 4: DECISION MAKING & BOTTOM ROW ----
  
  if (distance <= LEVEL_LOW) {
    // NORMAL LEVEL
    digitalWrite(LED_GREEN, HIGH);
    digitalWrite(LED_YELLOW, LOW);
    digitalWrite(LED_RED, LOW);
    digitalWrite(RELAY_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);
    
    lcd.setCursor(0, 1);
    lcd.print("Status: NORMAL  "); // Padded to 16 chars
    
  } else if (distance > LEVEL_LOW && distance <= LEVEL_CRITICAL) {
    // LOW LEVEL
    digitalWrite(LED_GREEN, LOW);
    digitalWrite(LED_YELLOW, HIGH);
    digitalWrite(LED_RED, LOW);
    digitalWrite(RELAY_PIN, HIGH);
    digitalWrite(BUZZER_PIN, LOW);
    
    lcd.setCursor(0, 1);
    lcd.print("Status: LOW!    "); // Padded to 16 chars
    
  } else {
    // CRITICAL LEVEL
    digitalWrite(LED_GREEN, LOW);
    digitalWrite(LED_YELLOW, LOW);
    digitalWrite(LED_RED, HIGH);
    digitalWrite(RELAY_PIN, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);
    
    lcd.setCursor(0, 1);
    lcd.print("CRITICAL:PUMP ON"); // Exactly 16 chars
  }
  
  // ---- STEP 5: WAIT ----
  // 500ms is perfect for a stable, readable display.
  delay(500);
}