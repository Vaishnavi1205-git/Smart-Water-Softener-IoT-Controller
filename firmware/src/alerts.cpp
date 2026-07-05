#include "../include/alerts.h"
#include "../include/config.h"
#include "../include/utils.h"

// --- STATIC TIMING FOR ALARMS ---
static unsigned long lastBuzzerTime = 0;
static bool buzzerState = false;

// --- ALERT EVALUATION & HEALTH SCORE COMPUTATION ---
void checkAlerts() {
  if (currentState == STATE_FAULT) {
    currentAlert = "FAULT: " + faultReason;
    return;
  }

  if (saltLevel < CRITICAL_LOW_SALT_PCT) {
    currentAlert = "CRITICAL LOW SALT";
  } else if (saltLevel < LOW_SALT_WARNING_PCT) {
    currentAlert = "LOW SALT WARNING";
  } else if (waterPressure < CRITICAL_LOW_PRESSURE) {
    currentAlert = "LOW PRESSURE ALERT";
  } else if (tdsValue >= HIGH_TDS_THRESHOLD) {
    currentAlert = "HIGH TDS DETECTED";
  } else if (!powerIsMain) {
    currentAlert = "RUNNING ON BATTERY";
  } else {
    currentAlert = "None";
  }

  // --- HEALTH SCORE CALCULATION ---
  // Calculates device health from 0 to 100%
  int score = 100;
  if (saltLevel < CRITICAL_LOW_SALT_PCT) score -= 40;
  else if (saltLevel < LOW_SALT_WARNING_PCT) score -= 15;
  
  if (waterPressure < CRITICAL_LOW_PRESSURE) score -= 30;

  if (tdsValue > 800) score -= 30;
  else if (tdsValue > HIGH_TDS_THRESHOLD) score -= 15;
  
  if (!powerIsMain) score -= 20;

  healthScore = constrain(score, 0, 100);
}

// --- AUDIBLE BUZZER ALARMS ---
void soundAlarm(int pattern) {
  if (pattern == 1) { // Pulsing buzzer for critical fault
    if (millis() - lastBuzzerTime >= 500) {
      lastBuzzerTime = millis();
      buzzerState = !buzzerState;
      if (buzzerState) {
        tone(PIN_BUZZER, 1000); // 1 kHz pitch
      } else {
        noTone(PIN_BUZZER);
      }
    }
  } else if (pattern == 2) { // Short double beep for rejected commands / minor warning
    tone(PIN_BUZZER, 2000, 100);
    delay(150);
    tone(PIN_BUZZER, 2000, 100);
  }
}

// --- LOCAL LED VISUAL INDICATORS ---
void updateLEDs() {
  if (currentState == STATE_FAULT) {
    digitalWrite(PIN_LED_GREEN, LOW);
    digitalWrite(PIN_LED_BLUE, LOW);
    digitalWrite(PIN_LED_RED, HIGH);
  } else if (currentState == STATE_REGEN_RUNNING) {
    digitalWrite(PIN_LED_GREEN, LOW);
    digitalWrite(PIN_LED_RED, LOW);
    // Blue LED behavior is controlled inside executeRegenerationCycle() in state_machine.cpp
  } else {
    // Normal monitoring service state
    digitalWrite(PIN_LED_GREEN, HIGH);
    digitalWrite(PIN_LED_BLUE, LOW);
    digitalWrite(PIN_LED_RED, LOW);
  }

  // Salt Level Warning LED (Yellow LED)
  if (saltLevel < LOW_SALT_WARNING_PCT) {
    // Blink yellow if critically low, solid if warning level
    if (saltLevel < CRITICAL_LOW_SALT_PCT) {
      digitalWrite(PIN_LED_YELLOW, (millis() / 400) % 2);
    } else {
      digitalWrite(PIN_LED_YELLOW, HIGH);
    }
  } else {
    digitalWrite(PIN_LED_YELLOW, LOW);
  }
}
