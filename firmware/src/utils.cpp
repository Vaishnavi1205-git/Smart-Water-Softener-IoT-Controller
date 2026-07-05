#include "../include/utils.h"
#include <time.h>

// --- DEFINE GLOBAL PERIPHERAL OBJECTS ---
// (These were declared extern in utils.h)
// Note: We use the default ESP32 LiquidCrystal_I2C and Servo libraries.
// Under Wokwi, default I2C address is 0x27.
// WidgetTerminal is declared for V11.

// --- UTILITY FUNCTIONS IMPLEMENTATION ---

void updateLcd() {
  lcd.clear();
  
  if (currentState == STATE_FAULT) {
    lcd.setCursor(0, 0);
    lcd.print("!! FAULT !!");
    lcd.setCursor(0, 1);
    lcd.print(faultReason.substring(0, 16));
    return;
  }
  
  if (currentState == STATE_REGEN_RUNNING) {
    lcd.setCursor(0, 0);
    lcd.print("REGENERATION...");
    lcd.setCursor(0, 1);
    switch (regenStage) {
      case 0: lcd.print("1. BACKWASH"); break;
      case 1: lcd.print("2. BRINE DRAW"); break;
      case 2: lcd.print("3. FAST RINSE"); break;
      case 3: lcd.print("4. BRINE REFILL"); break;
    }
    return;
  }

  // Normal Screen Page Rotation (rotates every loop step)
  static int screenPage = 0;
  screenPage = (screenPage + 1) % 3;
  switch (screenPage) {
    case 0:
      lcd.setCursor(0, 0);
      lcd.print("STATUS: ");
      if (currentState == STATE_MONITORING) lcd.print("MONITOR");
      else if (currentState == STATE_REGEN_REQUIRED) lcd.print("REGEN REQ");
      
      lcd.setCursor(0, 1);
      lcd.print("TDS: ");
      lcd.print(tdsValue);
      lcd.print(" ppm");
      break;
    case 1:
      lcd.setCursor(0, 0);
      lcd.print("FLOW: ");
      lcd.print(waterFlow, 1);
      lcd.print(" L/min");
      lcd.setCursor(0, 1);
      lcd.print("PRES: ");
      lcd.print(waterPressure, 1);
      lcd.print(" PSI");
      break;
    case 2:
      lcd.setCursor(0, 0);
      lcd.print("SALT LEVEL: ");
      lcd.print(saltLevel, 0);
      lcd.print("%");
      lcd.setCursor(0, 1);
      lcd.print("POWER: ");
      lcd.print(powerIsMain ? "MAIN-AC" : "BATTERY");
      break;
  }
}

void sendTelemetry() {
  if (WiFi.status() == WL_CONNECTED && Blynk.connected()) {
    String stateString = "UNKNOWN";
    switch (currentState) {
      case STATE_IDLE: stateString = "IDLE"; break;
      case STATE_MONITORING: stateString = "MONITORING"; break;
      case STATE_REGEN_REQUIRED: stateString = "REGEN_REQUIRED"; break;
      case STATE_REGEN_RUNNING: stateString = "REGEN_RUNNING"; break;
      case STATE_FAULT: stateString = "FAULT"; break;
    }

    Blynk.virtualWrite(V0, stateString);
    Blynk.virtualWrite(V1, waterFlow);
    Blynk.virtualWrite(V2, waterPressure);
    Blynk.virtualWrite(V3, saltLevel);
    Blynk.virtualWrite(V4, tdsValue);
    Blynk.virtualWrite(V5, powerIsMain ? "Main Power (AC)" : "Backup Battery");
    Blynk.virtualWrite(V7, currentAlert);
    Blynk.virtualWrite(V8, healthScore);
    
    // Synchronize UI switch position for regen
    if (currentState != STATE_REGEN_RUNNING) {
      Blynk.virtualWrite(V6, 0);
    } else {
      Blynk.virtualWrite(V6, 1);
    }

    // Send Last Updated Timestamp (V10)
    struct tm timeinfo;
    if (getLocalTime(&timeinfo)) {
      char timeStringBuff[50];
      strftime(timeStringBuff, sizeof(timeStringBuff), "%Y-%m-%d %H:%M:%S", &timeinfo);
      Blynk.virtualWrite(V10, String(timeStringBuff));
    } else {
      Blynk.virtualWrite(V10, "Time Syncing...");
    }

    Serial.println("[TELEMETRY] Sent to Blynk: State=" + stateString + " TDS=" + String(tdsValue) + " Salt=" + String(saltLevel) + "%");
  }
}

void logEvent(String eventType, String details) {
  // Output logs to Serial Monitor
  String logString = "[" + eventType + "] " + details;
  Serial.println(logString);
  
  // Send Activity History to Blynk Terminal Widget (V11)
  if (Blynk.connected()) {
    terminal.println(logString);
    terminal.flush();
  }
}

void recoverState() {
  int savedStateVal = preferences.getInt("state", 1); // Default to Monitoring (1)
  
  // Safety override: if the device shut down mid-regeneration, force it to FAULT
  // and alert the operator instead of blindly starting the mechanical cycle again.
  if (savedStateVal == STATE_REGEN_RUNNING) {
    currentState = STATE_FAULT;
    faultReason = "ABORTED BY POWER OUTAGE";
    logEvent("POWER_RECOVERY", "Warning: System rebooted during a regeneration cycle. Marked as FAULT for safety.");
  } else {
    currentState = (DeviceState)savedStateVal;
    logEvent("POWER_RECOVERY", "System state recovered: " + String(savedStateVal));
  }
}

void saveState() {
  preferences.putInt("state", (int)currentState);
}
