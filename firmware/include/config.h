#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// --- BLYNK CONFIGURATION ---
// WARNING: Replace these credentials with your own before pushing to a public repo.
// In production, load from encrypted NVS storage — never commit live tokens.
#define BLYNK_TEMPLATE_ID   "TMPL3Uft5Yz8z"
#define BLYNK_TEMPLATE_NAME "Smart Water Softener IoT Controller MVP"
#define BLYNK_AUTH_TOKEN    "SVJNxK-YCYc1ArAWrNIp_MvYeHMF2A8a"

// --- WIFI CREDENTIALS ---
#define WIFI_SSID     "Wokwi-GUEST"
#define WIFI_PASSWORD ""

// --- PIN DEFINITIONS ---
#define PIN_FLOW_POT         34
#define PIN_PRESS_POT        35
#define PIN_TDS_POT          32
#define PIN_POWER_SW         19
#define PIN_VALVE_SERVO      13
#define PIN_BUZZER           12
#define PIN_ULTRASONIC_TRIG  5
#define PIN_ULTRASONIC_ECHO  18
#define PIN_LED_GREEN        25
#define PIN_LED_BLUE         26
#define PIN_LED_RED          27
#define PIN_LED_YELLOW       14

// --- CONSTANTS & THRESHOLDS ---
extern const float CRITICAL_LOW_PRESSURE; // PSI
extern const float LOW_SALT_WARNING_PCT;  // %
extern const float CRITICAL_LOW_SALT_PCT; // %
extern const int HIGH_TDS_THRESHOLD;       // ppm
#define FILTER_SIZE 5

// --- REGENERATION STAGE DURATIONS (ms) ---
extern const unsigned long DURATION_BACKWASH;
extern const unsigned long DURATION_BRINE_DRAW;
extern const unsigned long DURATION_FAST_RINSE;
extern const unsigned long DURATION_REFILL;

// --- STATE MACHINE ENUMS ---
enum DeviceState {
  STATE_IDLE = 0,
  STATE_MONITORING = 1,
  STATE_REGEN_REQUIRED = 2,
  STATE_REGEN_RUNNING = 3,
  STATE_FAULT = 4
};

// --- GLOBAL VARIABLES (EXTERN DECLARATIONS) ---
extern DeviceState currentState;
extern String faultReason;
extern String currentAlert;
extern bool powerIsMain;

extern float waterFlow;
extern float waterPressure;
extern float saltLevel;
extern int tdsValue;
extern int healthScore;

extern unsigned long regenStartTime;
extern int regenStage; // 0=Backwash, 1=Brine Draw, 2=Fast Rinse, 3=Refill, 4=Completed
extern unsigned long stageTimer;
extern bool manualRegenRequest;

#endif // CONFIG_H
