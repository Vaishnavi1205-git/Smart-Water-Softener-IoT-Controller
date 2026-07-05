# Ecowell Smart Water Softener IoT Controller MVP

[![Wokwi Simulation](https://img.shields.io/badge/Wokwi-Simulation-blue?logo=browser)](https://wokwi.com/projects/468613067225197569)
[![Blynk Cloud](https://img.shields.io/badge/Blynk-IoT%20Cloud-green?logo=blynk)](dashboard/Blynk_Setup.md)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Target Platform: ESP32](https://img.shields.io/badge/Platform-ESP32-red?logo=espressif)](firmware/SmartWaterSoftener.ino)

**Submitted by:** Vaishnavi Pillalamarri &nbsp;|&nbsp; IoT Engineer Intern Application &nbsp;|&nbsp; Ecowell India, JP Nagar, Bengaluru

An advanced IoT-enabled Controller MVP for Ecowell India's Smart Water Softener product line. Designed with a **safety-first approach**, the system monitors line pressure, water flow, brine tank salt levels, and water TDS quality. It features a non-blocking embedded state machine, local I2C display, buzzer alarms, and bidirectionally syncs data with the Blynk IoT Cloud platform for remote monitoring and controlled regeneration cycles.

> **Quick Start:** &nbsp;[▶ Open Wokwi Simulation](https://wokwi.com/projects/468613067225197569) &nbsp;|&nbsp; [📄 Read the Technical Report](docs/Report.pdf) &nbsp;|&nbsp; [🎬 Demo Steps](demo/Demo_Steps.md)

---

## 📸 Simulation & Dashboard Overview

### Wokwi Simulator & Circuit Schematic
The hardware layout is fully simulated on Wokwi with interactive controls for water quality (TDS), pressure, flow rate, salt height, power source, and active solenoid control.

![Wokwi Simulation Layout](wokwi/screenshot.png)

### Blynk Mobile & Web Dashboard
The operator dashboard displays real-time gauge metrics, current FSM states, active alarms, terminal history logs, and secure buttons for remote regeneration and fault clearing.

![Blynk Dashboard View](dashboard/Dashboard_Screenshot.png)

---

## 🏗️ System Architecture

The project implements a classic 3-tier IoT architecture mapping physical sensor inputs to interactive cloud widgets.

![System Architecture Diagram](docs/Architecture_Diagram.png)

1. **Physical Layer**: An ESP32 DevKit reads analog and digital sensors (flow, pressure, TDS, salt distance, power source). It processes these through a **Moving Average Noise Filter**, handles state machine transitions, controls a bypass valve servo, and drives local status LEDs/alarms and a 16x2 LCD.
2. **Communication Layer**: Operates a non-blocking WiFi client that synchronizes time via **NTP (`pool.ntp.org`)** and updates the Blynk IoT platform over a secured socket session.
3. **Presentation & Application Layer**: Offers real-time remote telemetry visualization, system event notifications, and command inputs via the **Blynk Mobile App** and **Web Dashboard**.

---

## ⚡ Finite State Machine (FSM)

The controller operates as an active event-driven state machine to ensure continuous water safety.

![FSM State Transitions](docs/State_Machine.png)

- **`STATE_IDLE`**: Initial booting and self-testing state.
- **`STATE_MONITORING`**: Active Service mode. Measures water parameters and pipes soft water to the household.
- **`STATE_REGEN_REQUIRED`**: High TDS detected. Advises the user that regeneration is necessary.
- **`STATE_REGEN_RUNNING`**: Executes a 4-stage mechanical washing cycle (Backwash, Brine Draw, Fast Rinse, Refill).
- **`STATE_FAULT`**: Critical safety state. Forces the valve to bypass, sounds a local buzzer alarm, and shuts down execution.

---

## 🔒 Safety-First Design Strategy

Traditional IoT controllers trigger commands blindly. This MVP implements strict validation filters to prevent hardware damage, dry runs, flooding, or salt tank overflow:

### 1. Pre-Regeneration Interlocks
Regeneration consumes water and power. A cycle **will be blocked** (raising double-beep alerts and resetting Blynk UI command widgets) if:
- **Salt Level is Critically Low (<10%)**: Avoids circulating unsoftened water without brine.
- **Water Pressure is Critically Low (<15 PSI)**: Prevents dry-running pumps or failing backwash due to water unavailability.
- **Battery Backup Mode is Active**: Restricts high-power mechanical cycles during AC power outages to preserve backup battery life.
- **An Active Fault is Present**: Blocks operations until the system has been physically cleared and reset.

### 2. Live Mid-Cycle Safety Audits
During active regeneration, if line pressure drops below 15 PSI or mains power is lost, the controller **instantly aborts the cycle**, transitions to `STATE_FAULT`, sound alarms, and resets the bypass valve.

### 3. Flow Verification
During the **Backwash** stage (first 10 seconds), if the water flow rate drops below `2.0 L/min` after 4 seconds, the controller declares a blockage, enters `STATE_FAULT`, and triggers alarms.

### 4. Non-Volatile State Recovery
Flashed using ESP32's `Preferences` library. If a power outage occurs mid-regeneration, the device **aborts the cycle and boots directly into `STATE_FAULT`** rather than restarting mechanical operations blindly.

---

## 🔌 Hardware Pin Mapping

| Component | Pin | Signal Type | Description |
| :--- | :---: | :---: | :--- |
| **Flow Potentiometer** | `GPIO 34` | Analog Input | Simulates water flow rate (0.0 - 60.0 L/min) |
| **Pressure Potentiometer** | `GPIO 35` | Analog Input | Simulates inlet water pressure (0.0 - 100.0 PSI) |
| **TDS Potentiometer** | `GPIO 32` | Analog Input | Simulates water Total Dissolved Solids (50 - 2000 ppm) |
| **Power Selector Switch** | `GPIO 19` | Digital Input | Selects Mains AC Power vs. Battery Backup |
| **Ultrasonic TRIG** | `GPIO 5` | Digital Output | Salt tank height sensor trigger pulse |
| **Ultrasonic ECHO** | `GPIO 18` | Digital Input | Salt tank height sensor echo return pulse |
| **Bypass Valve Servo** | `GPIO 13` | PWM Output | Actuates the bypass/service control valve |
| **Alarm Buzzer** | `GPIO 12` | Digital Output | Drives audible alerts (continuous/short warnings) |
| **Green Status LED** | `GPIO 25` | Digital Output | Indicates Monitoring/Service mode active |
| **Blue Status LED** | `GPIO 26` | Digital Output | Blinks during active Regeneration |
| **Red Status LED** | `GPIO 27` | Digital Output | Lights solid during active Fault state |
| **Yellow Status LED** | `GPIO 14` | Digital Output | Alerts operator of low/critical salt level |
| **I2C LCD SDA** | `GPIO 21` | I2C Data | Interfaces with the local 16x2 LCD display |
| **I2C LCD SCL** | `GPIO 22` | I2C Clock | Interfaces with the local 16x2 LCD display |

---

## ☁️ Blynk Cloud Virtual Pin Register

The dashboard interacts with the device using the following virtual data channels:

| Pin | Symbol | Type | Range / Value | Direction | Function |
| :---: | :--- | :---: | :---: | :---: | :--- |
| **V0** | `currentState` | String | `IDLE`, `MONITORING`, etc. | Device → Cloud | Displays current FSM state banner |
| **V1** | `waterFlow` | Double | `0.0 - 60.0 L/min` | Device → Cloud | Water flow rate gauge |
| **V2** | `waterPressure` | Double | `0.0 - 100.0 PSI` | Device → Cloud | Water inlet pressure gauge |
| **V3** | `saltLevel` | Double | `0.0 - 100.0 %` | Device → Cloud | Brine salt level gauge |
| **V4** | `tdsValue` | Integer | `50 - 2000 ppm` | Device → Cloud | Water TDS value gauge |
| **V5** | `powerIsMain` | String | `"Main Power" / "Battery"` | Device → Cloud | Power source indicator label |
| **V6** | `manualRegen` | Integer | `0` or `1` | Bidirectional | Trigger command toggle switch |
| **V7** | `currentAlert` | String | Diagnostic text | Device → Cloud | High-priority active alert text |
| **V8** | `healthScore` | Integer | `0 - 100 %` | Device → Cloud | Computed overall hardware health |
| **V9** | `resetFault` | Integer | `0` or `1` | Cloud → Device | Operator fault reset button |
| **V10**| `lastUpdated` | String | Time String (NTP) | Device → Cloud | Time of last telemetric check-in |
| **V11**| `terminal` | String | Log Stream | Device → Cloud | Activity history terminal widget |

---

## 🚀 How to Run the Simulator

1. Set up your Blynk account and configure your template by following the [Blynk Setup Guide](dashboard/Blynk_Setup.md).
2. Open the live simulation directly: **[wokwi.com/projects/468613067225197569](https://wokwi.com/projects/468613067225197569)** — no setup needed.
3. To run on your own Wokwi account, copy [wokwi/diagram.json](wokwi/diagram.json) into a new ESP32 project.
4. Copy the firmware from the [Firmware folder](firmware/) into your Wokwi code tabs.
5. Update **Blynk Credentials** in `firmware/include/config.h` with your own Template ID and Auth Token.
6. Press the **Start Simulation** button in Wokwi.
7. Follow the [Step-by-Step Demo Guide](demo/Demo_Steps.md) to test all device states.

---

## 📈 Future Scope & Improvements (Version 2)

- **Predictive Salt Depletion Alerts**: Using machine learning on flow histories to forecast the exact date salt refills are needed.
- **Over-The-Air (OTA) Updates**: Implementing secure firmware updates via Blynk OTA.
- **Low-Power Deep Sleep**: Sleeping between sensor reads when zero flow is detected to conserve backup battery power.
- **Wi-Fi Provisioning Manager**: Using a Captive Portal (e.g., WiFiManager) to configure Wi-Fi credentials locally rather than hardcoding them.
- **Physical Modbus RTU/RS485 Integration**: For heavy-duty industrial valves used in large building water systems.
- **WhatsApp/SMS Alert Gateway**: Integrating Blynk webhooks with Twilio to send direct alerts to technicians.
