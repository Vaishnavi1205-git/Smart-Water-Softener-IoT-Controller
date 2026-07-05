#include "include/config.h"
#include "include/sensors.h"
#include "include/state_machine.h"
#include "include/alerts.h"
#include "include/utils.h"

// --- CONSTANTS & THRESHOLDS DEFINITIONS ---
const float CRITICAL_LOW_PRESSURE = 15.0; // PSI
const float LOW_SALT_WARNING_PCT = 25.0;  // %
const float CRITICAL_LOW_SALT_PCT = 10.0; // %
const int HIGH_TDS_THRESHOLD = 400;       // ppm

// Stage Durations (in Milliseconds for simulation speed)
const unsigned long DURATION_BACKWASH   = 10000; // 10s
const unsigned long DURATION_BRINE_DRAW  = 15000; // 15s
const unsigned long DURATION_FAST_RINSE = 10000; // 10s
const unsigned long DURATION_REFILL     = 10000; // 10s

// --- GLOBAL STATE VARIABLES DEFINITIONS ---
DeviceState currentState = STATE_IDLE;
String faultReason = "";
String currentAlert = "None";
bool powerIsMain = true; // true = Main Power, false = Battery Backup

float waterFlow = 0.0;      // L/min
float waterPressure = 0.0;  // PSI
float saltLevel = 100.0;    // %
int tdsValue = 150;         // ppm
int healthScore = 100;      // %

unsigned long regenStartTime = 0;
int regenStage = 0; // 0=Backwash, 1=Brine Draw, 2=Fast Rinse, 3=Refill, 4=Completed
unsigned long stageTimer = 0;
bool manualRegenRequest = false;

// --- TIMING CONFIGURATIONS ---
unsigned long lastTelemetryTime = 0;
const unsigned long TELEMETRY_INTERVAL = 3000; // 3 seconds
unsigned long lastSensorReadTime = 0;
const unsigned long SENSOR_READ_INTERVAL = 500; // 500 ms

// --- BLYNK REMOTE COMMAND INPUTS ---

BLYNK_WRITE(V6) {
  // Remote regeneration command button
  int pinValue = param.asInt();
  if (pinValue == 1) {
    logEvent("COMMAND", "Remote Regen trigger received via Blynk");
    if (currentState == STATE_MONITORING || currentState == STATE_REGEN_REQUIRED) {
      if (performRegenPreChecks(true)) {
        currentState = STATE_REGEN_RUNNING;
        regenStartTime = millis();
        regenStage = 0;
        stageTimer = millis();
        logEvent("REGEN", "Regeneration Started remotely");
      } else {
        Blynk.virtualWrite(V6, 0); // Reset button immediately if safety failed
      }
    } else {
      logEvent("WARNING", "Regen command rejected: Invalid State");
      Blynk.virtualWrite(V6, 0);
    }
  }
}

BLYNK_WRITE(V9) {
  // Clear fault button
  int pinValue = param.asInt();
  if (pinValue == 1) {
    logEvent("COMMAND", "Reset Fault command received via Blynk");
    if (currentState == STATE_FAULT) {
      // Check if fault condition still exists before resetting
      readSensors();
      if (waterPressure < CRITICAL_LOW_PRESSURE) {
        logEvent("FAULT_RESET_FAILED", "Cannot reset: Pressure still critically low");
        currentAlert = "RESET FAIL: LOW PRESS";
      } else if (saltLevel < CRITICAL_LOW_SALT_PCT) {
        logEvent("FAULT_RESET_FAILED", "Cannot reset: Salt critically low");
        currentAlert = "RESET FAIL: LOW SALT";
      } else {
        currentState = STATE_MONITORING;
        faultReason = "";
        currentAlert = "None";
        digitalWrite(PIN_LED_RED, LOW);
        noTone(PIN_BUZZER);
        logEvent("SYSTEM", "Fault successfully cleared by operator");
        saveState();
      }
    }
    Blynk.virtualWrite(V9, 0); // Reset Blynk button state
  }
}

// --- ARDUINO SETUP ---
void setup() {
  Serial.begin(115200);
  Serial.println("================================================");
  Serial.println("Ecowell Smart Water Softener IoT Controller MVP");
  Serial.println("================================================");
  
  // Initialize LEDs
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_BLUE, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_LED_YELLOW, OUTPUT);
  
  // Power indicator initialization
  digitalWrite(PIN_LED_GREEN, HIGH);
  
  // Initialize Switch and Buzzer (other pin configurations are inside initSensors())
  pinMode(PIN_POWER_SW, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  
  // Initialize sensors configuration (pullups, triggers, echoes, filters)
  initSensors();
  
  // Initialize bypass valve servo
  valveServo.attach(PIN_VALVE_SERVO);
  valveServo.write(0); // Service position (0 degrees)
  
  // Initialize liquid crystal display
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Ecowell Softener");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");
  delay(1500);
  
  // Recover state from flash memory (ESP32 Preferences library)
  preferences.begin("softener", false);
  recoverState();
  
  // Connect to WiFi and Blynk (Non-blocking network connections)
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Connecting WiFi...");
  
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int wifiTimeout = 0;
  while (WiFi.status() != WL_CONNECTED && wifiTimeout < 15) {
    delay(200);
    wifiTimeout++;
    lcd.setCursor(0, 1);
    lcd.print("Attempt: " + String(wifiTimeout));
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("WiFi Connected!");
    Serial.println("WiFi Connected. IP: " + WiFi.localIP().toString());
    
    // Configure time using NTP (UTC+5:30 offset for India)
    configTime(19800, 0, "pool.ntp.org");
    
    // Connect to Blynk cloud server
    Blynk.config(BLYNK_AUTH_TOKEN);
    if (Blynk.connect(4000)) {
      lcd.setCursor(0, 1);
      lcd.print("Blynk Connected!");
      logEvent("BOOT", "Controller booted. Online. State recovered: " + String(currentState));
    } else {
      lcd.setCursor(0, 1);
      lcd.print("Blynk Offline (Skip)");
      Serial.println("Blynk connection timed out. Running in Offline Mode.");
      logEvent("BOOT_OFFLINE", "Controller booted. Blynk Server Offline.");
    }
  } else {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("WiFi Failed!");
    lcd.setCursor(0, 1);
    lcd.print("Running Offline");
    Serial.println("WiFi not found. Running in Offline Mode.");
    logEvent("BOOT_OFFLINE", "Controller booted. WiFi Network Unavailable.");
  }
  delay(1500);
  
  // Pre-fill moving average filter history
  for (int i = 0; i < FILTER_SIZE; i++) {
    readSensors();
    delay(50);
  }
  
  // Move to monitoring mode if system is idling initially
  if (currentState == STATE_IDLE) {
    currentState = STATE_MONITORING;
    saveState();
  }
}

// --- ARDUINO MAIN LOOP ---
void loop() {
  // Handle Blynk background processes if server is online
  if (Blynk.connected()) {
    Blynk.run();
  }
  
  // Periodic read and state evaluations (500 ms)
  if (millis() - lastSensorReadTime >= SENSOR_READ_INTERVAL) {
    lastSensorReadTime = millis();
    readSensors();
    checkAlerts();
    handleStateMachine();
    updateLcd();
    updateLEDs();
  }
  
  // Periodic Blynk telemetry updates (3 seconds)
  if (millis() - lastTelemetryTime >= TELEMETRY_INTERVAL) {
    lastTelemetryTime = millis();
    sendTelemetry();
  }
}
