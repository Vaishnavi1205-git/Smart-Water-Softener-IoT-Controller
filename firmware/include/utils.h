#ifndef UTILS_H
#define UTILS_H

#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>
#include <Preferences.h>
#include <BlynkSimpleEsp32.h>
#include "config.h"

// --- EXTERN DECLARATIONS FOR PERIPHERAL OBJECTS ---
extern LiquidCrystal_I2C lcd;
extern Servo valveServo;
extern Preferences preferences;
extern WidgetTerminal terminal;

// --- FUNCTION DECLARATIONS ---
void updateLcd();
void sendTelemetry();
void logEvent(String eventType, String details);
void recoverState();
void saveState();

#endif // UTILS_H
