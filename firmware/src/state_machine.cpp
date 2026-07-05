#include "../include/state_machine.h"
#include "../include/sensors.h"
#include "../include/alerts.h"
#include "../include/utils.h"

// --- STATE MACHINE HANDLING ---
void handleStateMachine() {
  switch (currentState) {
    case STATE_IDLE:
      currentState = STATE_MONITORING;
      saveState();
      break;

    case STATE_MONITORING:
      valveServo.write(0); // Ensure valve is in service position (0 degrees)
      
      // Safety Fault Check
      if (waterPressure < CRITICAL_LOW_PRESSURE) {
        currentState = STATE_FAULT;
        faultReason = "CRITICAL LOW PRESSURE";
        logEvent("FAULT", "System entered fault: Pressure dropped to " + String(waterPressure) + " PSI");
        saveState();
        break;
      }
      
      // State transition checks
      if (tdsValue >= HIGH_TDS_THRESHOLD) {
        currentState = STATE_REGEN_REQUIRED;
        logEvent("WARNING", "Regen required: High TDS detected: " + String(tdsValue) + " ppm");
        saveState();
      }
      break;

    case STATE_REGEN_REQUIRED:
      // In this state, we wait for a scheduled trigger, manual press, or Blynk command.
      // Auto-start regeneration after 10 seconds of high TDS if pre-checks pass
      // We use static timer to track high TDS duration inside this state
      static unsigned long highTdsStartTime = 0;
      if (highTdsStartTime == 0) {
        highTdsStartTime = millis();
      }
      
      if (tdsValue >= HIGH_TDS_THRESHOLD) {
        if (millis() - highTdsStartTime > 10000) { // 10 seconds of high TDS
          if (performRegenPreChecks(false)) {
            currentState = STATE_REGEN_RUNNING;
            regenStartTime = millis();
            regenStage = 0;
            stageTimer = millis();
            logEvent("REGEN", "Automated Regeneration started (High TDS trigger)");
            saveState();
            highTdsStartTime = 0; // Reset
          }
        }
      } else {
        highTdsStartTime = 0; // Reset timer if TDS fluctuates below threshold
      }
      
      // Return to monitoring if TDS drops below threshold without regeneration running (e.g. sensor fluctuation)
      if (tdsValue < HIGH_TDS_THRESHOLD - 50) {
        currentState = STATE_MONITORING;
        logEvent("SYSTEM", "TDS returned to normal range. Regen requirement cleared.");
        saveState();
        highTdsStartTime = 0;
      }
      break;

    case STATE_REGEN_RUNNING:
      executeRegenerationCycle();
      break;

    case STATE_FAULT:
      applySafetyAction();
      soundAlarm(1); // Pulsing alarm
      break;
  }
}

// --- REMOTE REGENERATION SAFETY CHECKS ---
bool performRegenPreChecks(bool verbose) {
  if (saltLevel < CRITICAL_LOW_SALT_PCT) {
    if (verbose) logEvent("REGEN_BLOCKED", "Salt level critically low (" + String(saltLevel) + "%)");
    currentAlert = "REGEN BLOCKED: NO SALT";
    soundAlarm(2); // Double beep warning
    return false;
  }
  
  if (waterPressure < CRITICAL_LOW_PRESSURE) {
    if (verbose) logEvent("REGEN_BLOCKED", "Inlet pressure too low (" + String(waterPressure) + " PSI)");
    currentAlert = "REGEN BLOCKED: NO PRESSURE";
    soundAlarm(2);
    return false;
  }

  if (!powerIsMain) {
    if (verbose) logEvent("REGEN_BLOCKED", "Battery backup mode active. Cannot run high-power cycle.");
    currentAlert = "REGEN BLOCKED: NO MAIN POWER";
    soundAlarm(2);
    return false;
  }

  if (currentState == STATE_FAULT) {
    if (verbose) logEvent("REGEN_BLOCKED", "System is in a FAULT state");
    return false;
  }

  return true;
}

// --- REGENERATION STAGES EXECUTION ---
void executeRegenerationCycle() {
  unsigned long elapsed = millis() - stageTimer;

  // Live safety checks during regeneration
  if (waterPressure < CRITICAL_LOW_PRESSURE) {
    currentState = STATE_FAULT;
    faultReason = "PRESSURE DROPPED DURING REGEN";
    logEvent("REGEN_FAILED", "Critical Failure: Pressure lost during regeneration");
    applySafetyAction();
    saveState();
    return;
  }

  if (!powerIsMain) {
    currentState = STATE_FAULT;
    faultReason = "POWER LOSS DURING REGEN";
    logEvent("REGEN_FAILED", "Critical Failure: Power loss occurred mid-cycle");
    applySafetyAction();
    saveState();
    return;
  }

  switch (regenStage) {
    case 0: // Stage 1: BACKWASH
      valveServo.write(45); // Servo position for Backwash
      digitalWrite(PIN_LED_BLUE, (millis() / 250) % 2); // Fast Blink
      
      // Safety check: Backwash requires water flow. If flow is set to 0 (no water flowing), fault!
      if (elapsed > 4000 && waterFlow < 2.0) { 
        currentState = STATE_FAULT;
        faultReason = "NO FLOW IN BACKWASH";
        logEvent("REGEN_FAILED", "No flow detected during Backwash stage");
        saveState();
        return;
      }
      
      if (elapsed >= DURATION_BACKWASH) {
        logEvent("REGEN", "Stage 1: Backwash complete. Proceeding to Brine Draw.");
        regenStage = 1;
        stageTimer = millis();
      }
      break;

    case 1: // Stage 2: BRINE DRAW & SLOW RINSE
      valveServo.write(90); // Servo position for Brine Draw
      digitalWrite(PIN_LED_BLUE, (millis() / 500) % 2); // Slow Blink
      
      // As brine is drawn, simulate salt level decreasing slightly
      if (saltLevel > 5) {
        saltLevel -= 0.15; // Simulated drop per loop read
      }
      
      if (elapsed >= DURATION_BRINE_DRAW) {
        logEvent("REGEN", "Stage 2: Brine Draw complete. Proceeding to Fast Rinse.");
        regenStage = 2;
        stageTimer = millis();
      }
      break;

    case 2: // Stage 3: FAST RINSE
      valveServo.write(135); // Servo position for Fast Rinse
      digitalWrite(PIN_LED_BLUE, (millis() / 250) % 2); // Fast Blink
      
      if (elapsed >= DURATION_FAST_RINSE) {
        logEvent("REGEN", "Stage 3: Fast Rinse complete. Proceeding to Brine Refill.");
        regenStage = 3;
        stageTimer = millis();
      }
      break;

    case 3: // Stage 4: BRINE REFILL
      valveServo.write(180); // Servo position for Refill
      digitalWrite(PIN_LED_BLUE, HIGH); // Solid blue LED
      
      if (elapsed >= DURATION_REFILL) {
        logEvent("REGEN", "Stage 4: Refill complete. Regeneration successful.");
        regenStage = 4;
        
        // --- POST-REGEN CLEANUP ---
        // Immediately reflect refreshed sensor state without waiting for the
        // N-sample moving average window to flush on its own.
        // IMPORTANT: resetFilterBuffers() is used instead of direct array
        // access because tdsHistory[] and saltHistory[] are declared 'static'
        // inside sensors.cpp — accessing them directly from here is a C++
        // linker error (undefined symbol in the other translation unit).
        tdsValue = 85;
        resetFilterBuffers(85, saltLevel); // Safe cross-unit buffer reset

        // Reset physical hardware to service state BEFORE state transition
        valveServo.write(0);         // Return valve to service/bypass position
        digitalWrite(PIN_LED_BLUE, LOW);  // Blue regen LED off

        // Persist new state to NVS flash BEFORE returning to monitoring.
        // Without this saveState(), a power loss in the next few seconds
        // would leave NVS holding STATE_REGEN_RUNNING, causing the device
        // to incorrectly boot into STATE_FAULT on the next power-on.
        currentState = STATE_MONITORING;
        saveState();
        logEvent("REGEN", "Regeneration complete. System returned to service monitoring.");
      }
      break;
  }
}

// --- APPLY SAFETY FAILSHEET ACTIONS ---
void applySafetyAction() {
  valveServo.write(0); // Automatically force physical valve back to service/bypass position
  digitalWrite(PIN_LED_GREEN, LOW);
  digitalWrite(PIN_LED_BLUE, LOW);
  digitalWrite(PIN_LED_RED, HIGH); // Red light alarm
}
