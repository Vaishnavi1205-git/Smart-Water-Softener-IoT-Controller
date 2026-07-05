#include "../include/sensors.h"
#include "../include/config.h"
#include "../include/utils.h"

// --- STATIC FILTER BUFFERS ---
static float flowHistory[FILTER_SIZE];
static float pressHistory[FILTER_SIZE];
static float saltHistory[FILTER_SIZE];
static int tdsHistory[FILTER_SIZE];
static int filterIdx = 0;

// --- INITIALIZE SENSORS ---
void initSensors() {
  pinMode(PIN_POWER_SW, INPUT_PULLUP);
  pinMode(PIN_ULTRASONIC_TRIG, OUTPUT);
  pinMode(PIN_ULTRASONIC_ECHO, INPUT);

  // Initialize buffers
  for (int i = 0; i < FILTER_SIZE; i++) {
    flowHistory[i] = 0.0;
    pressHistory[i] = 50.0; // Default to normal pressure
    saltHistory[i] = 100.0; // Default to full salt
    tdsHistory[i] = 150;    // Default to clean water
  }
}

// --- READ SENSORS & APPLY MOVING AVERAGE FILTER ---
void readSensors() {
  // 1. Water Flow Rate (simulated from Potentiometer)
  // Maps 0-4095 ADC to 0.0 - 60.0 Liters/min
  int flowAdc = analogRead(PIN_FLOW_POT);
  float rawFlow = (flowAdc / 4095.0) * 60.0;

  // 2. Water Pressure (simulated from Potentiometer)
  // Maps 0-4095 ADC to 0.0 - 100.0 PSI
  int pressAdc = analogRead(PIN_PRESS_POT);
  float rawPress = (pressAdc / 4095.0) * 100.0;

  // 3. TDS (simulated from Potentiometer)
  // Maps 0-4095 ADC to 50 - 2000 ppm
  int tdsAdc = analogRead(PIN_TDS_POT);
  int rawTds = 50 + ((tdsAdc / 4095.0) * 1950);

  // 4. Salt Level (HC-SR04 Ultrasonic Distance Sensor)
  // Sensor sits at the top of the salt tank (10cm is full, 80cm is empty)
  digitalWrite(PIN_ULTRASONIC_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_ULTRASONIC_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_ULTRASONIC_TRIG, LOW);
  long duration = pulseIn(PIN_ULTRASONIC_ECHO, HIGH, 30000); // 30ms timeout
  float distance = 80.0; // Default to empty if timeout
  if (duration > 0) {
    distance = duration * 0.0343 / 2.0; // Distance in cm
  }
  
  // Constrain distance between tank limits (10cm - 80cm)
  distance = constrain(distance, 10.0, 80.0);
  // Map distance to salt level % using float-safe linear interpolation.
  // Arduino's built-in map() uses integer arithmetic and would truncate float values.
  // Formula: 10cm = 100% full, 80cm = 0% full (inverted linear scale)
  float rawSalt = 100.0 - ((distance - 10.0) / (80.0 - 10.0)) * 100.0;

  // 5. Power Status (Slide Switch GPIO 19)
  bool currentPowerMode = digitalRead(PIN_POWER_SW);
  if (currentPowerMode != powerIsMain) {
    powerIsMain = currentPowerMode;
    if (!powerIsMain) {
      logEvent("POWER_LOST", "Main Power failure! Switched to backup battery.");
      currentAlert = "BATTERY BACKUP";
    } else {
      logEvent("POWER_RESTORED", "Main power restored. Charging backup battery.");
      currentAlert = "None";
    }
  }

  // --- APPLY MOVING AVERAGE FILTER ---
  flowHistory[filterIdx] = rawFlow;
  pressHistory[filterIdx] = rawPress;
  saltHistory[filterIdx] = rawSalt;
  tdsHistory[filterIdx] = rawTds;
  filterIdx = (filterIdx + 1) % FILTER_SIZE;

  // Calculate averages
  float flowSum = 0;
  float pressSum = 0;
  float saltSum = 0;
  long tdsSum = 0;
  for (int i = 0; i < FILTER_SIZE; i++) {
    flowSum += flowHistory[i];
    pressSum += pressHistory[i];
    saltSum += saltHistory[i];
    tdsSum += tdsHistory[i];
  }
  waterFlow = flowSum / FILTER_SIZE;
  waterPressure = pressSum / FILTER_SIZE;
  saltLevel = saltSum / FILTER_SIZE;
  tdsValue = tdsSum / FILTER_SIZE;

  // Reduce flow simulation if pressure is zero
  if (waterPressure < 1.0) {
    waterFlow = 0.0;
  }
}

// --- RESET FILTER BUFFERS (called after successful regeneration) ---
// This is the ONLY function allowed to reset static filter arrays from
// outside sensors.cpp. Direct access from other .cpp files is a linker error.
void resetFilterBuffers(int tdsVal, float saltVal) {
  for (int i = 0; i < FILTER_SIZE; i++) {
    tdsHistory[i]  = tdsVal;
    saltHistory[i] = saltVal;
  }
  // Note: flow and pressure buffers are NOT reset — they reflect live
  // physical conditions that did not change during the regen cycle.
}
