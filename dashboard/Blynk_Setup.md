# Blynk Cloud IoT Dashboard Setup Guide

This guide describes how to configure the Blynk IoT Cloud platform for the **Smart Water Softener IoT Controller MVP**.

---

## 1. Create a Blynk Template

1. Log in to your [Blynk Developer Console](https://blynk.cloud/).
2. Navigate to **Templates** from the left-hand sidebar and click **+ New Template**.
3. Configure the template with the following details:
   - **Name**: `Smart Water Softener IoT Controller MVP`
   - **Hardware**: `ESP32`
   - **Connection Type**: `WiFi`
   - **Description**: `MVP Controller for monitoring water parameters, FSM states, and trigger safety-checked remote regeneration.`
4. Click **Done**.
5. Note down the generated template credentials shown on the screen:
   - `BLYNK_TEMPLATE_ID`
   - `BLYNK_TEMPLATE_NAME`
   - These are already configured in `firmware/include/config.h`.

---

## 2. Configure Datastreams

Navigate to the **Datastreams** tab within your template page and add the following virtual pins:

| Pin | Name | Data Type | Min | Max | Default | Unit | Description |
|---|---|---|---|---|---|---|---|
| **V0** | System State | String | - | - | `IDLE` | - | Current operating state of the device FSM |
| **V1** | Flow Rate | Double | 0.0 | 60.0 | 0.0 | `L/min` | Calculated filtered water flow rate |
| **V2** | Inlet Pressure | Double | 0.0 | 100.0 | 50.0 | `PSI` | Filtered system inlet line pressure |
| **V3** | Salt Level | Double | 0.0 | 100.0 | 100.0 | `%` | Remainder salt in the brine tank |
| **V4** | TDS (Water Quality) | Integer | 50 | 2000 | 150 | `ppm` | Filtered water Total Dissolved Solids |
| **V5** | Power Status | String | - | - | `Main Power (AC)` | - | Power mode status (Mains vs Backup Battery) |
| **V6** | Manual Regen Switch | Integer (GP) | 0 | 1 | 0 | - | Remote toggle switch button for regeneration |
| **V7** | Active Alert | String | - | - | `None` | - | Active alerts and fault diagnostics description |
| **V8** | Health Score | Integer | 0 | 100 | 100 | `%` | Computed overall system health score percentage |
| **V9** | Reset Fault Switch | Integer (GP) | 0 | 1 | 0 | - | Command button to reset safety fault state |
| **V10**| Last Updated Time | String | - | - | - | - | Time of last telemetry update from device (NTP) |
| **V11**| Activity History Log | String (Terminal) | - | - | - | - | Real-time terminal log feed showing system logs |

---

## 3. Design the Web Dashboard Layout

Navigate to the **Web Dashboard** tab and drag-and-drop the widgets to map them to the respective virtual pins:

1. **System State Banner**:
   - Widget: *Label* or *Value Display* mapped to **V0**.
2. **Active Alerts Display**:
   - Widget: *Value Display* mapped to **V7**.
3. **Health Score & Power Source**:
   - Widget: *Radial Gauge* or *Label* mapped to **V8** (Health Score).
   - Widget: *Label* mapped to **V5** (Power Status).
4. **Water Metrics (Flow & Pressure)**:
   - Widget: *Gauge* mapped to **V1** (Flow Rate, 0-60 L/min, Green color palette).
   - Widget: *Gauge* mapped to **V2** (Inlet Pressure, 0-100 PSI, Coral color palette).
5. **Brine & TDS Quality**:
   - Widget: *Radial Gauge* mapped to **V3** (Salt Level, 0-100%).
   - Widget: *Gauge* mapped to **V4** (TDS, 0-2000 ppm).
6. **Commands (Blynk Switches)**:
   - Widget: *Switch* or *Button* mapped to **V6** (Manual Regen, push button, sets V6 to 1).
   - Widget: *Button* mapped to **V9** (Reset Fault, momentary push button, sets V9 to 1).
7. **Diagnostics & Logging**:
   - Widget: *Terminal* mapped to **V11** (Activity History Log).
   - Widget: *Label* mapped to **V10** (Last Updated Time).

---

## 4. Deploy and Create a Device

1. Save the Template changes.
2. Go to the **Devices** section from the sidebar and click **+ Add Device**.
3. Choose **From Template** and select `Smart Water Softener IoT Controller MVP`.
4. Copy the Auth Token (`BLYNK_AUTH_TOKEN`) and replace the token value in `firmware/include/config.h` if you are using your own Blynk device.
