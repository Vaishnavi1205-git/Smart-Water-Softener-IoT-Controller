# Smart Water Softener IoT MVP - Step-by-Step Demo Guide

This guide is designed to help you execute a flawless **3 to 5 minutes demonstration video** or live presentation for your internship evaluation. Follow these sequential steps to showcase all core features, states, alerts, and safety mechanisms.

---

## 📋 Preparation & Setup
1. Open the [Wokwi Simulation](https://wokwi.com/projects/468613067225197569) in your web browser.
2. Open your **Blynk Mobile App** or log in to the **Blynk Web Console Dashboard**.
3. Arrange your windows so that the **Wokwi Simulator (including its Serial Monitor)** and the **Blynk Dashboard** are visible side-by-side.
4. **Initial Slide Switch Positions in Wokwi:**
   - **Slide Switch (Power Mode, GPIO 19)**: Set to **ON / Slide to Right** (Mains AC Power).
   - **TDS Potentiometer (GPIO 32)**: Set to middle (~150 ppm - normal water quality).
   - **Pressure Potentiometer (GPIO 35)**: Set to upper-middle (~50 PSI - normal water pressure).
   - **Flow Potentiometer (GPIO 34)**: Set to zero (~0 L/min - no flow).
   - **Ultrasonic Distance Sensor (Salt Tank)**: Click and set the distance slider to **10 cm** (representing 100% full salt tank).
5. Click the **Start Simulation (Play button)** in Wokwi.

---

## 🏃 Step 1: Boot & State Recovery
* **Action:** Watch the LCD screen and Serial Monitor output on boot.
* **Expected Result:**
  - LCD displays: `Ecowell Softener` → `Initializing...` → `Connecting WiFi...`.
  - The device establishes a connection to `Wokwi-GUEST` and connects to the Blynk cloud server.
  - The Serial Monitor outputs: `[BOOT] Controller booted. Online. State recovered: 1` (Monitoring).
  - The LCD begins rotating through the three information pages (Status & TDS, Flow & Pressure, Salt & Power).
  - The green LED (`PIN_LED_GREEN`) lights up solid, indicating the device is in active **Service/Monitoring** mode.

---

## 💧 Step 2: Normal Operation & Noise Filtering
* **Action:** Adjust the Water Flow, Inlet Pressure, and TDS potentiometers in Wokwi.
* **Expected Result:**
  - Drag the **Flow Potentiometer** slider. Notice the flow rate change smoothly on the LCD (Page 2) and on the Blynk dashboard (V1).
  - Drag the **Pressure Potentiometer** slider. Notice the pressure updates on the LCD (Page 2) and Blynk dashboard (V2).
  - Drag the **TDS Potentiometer** slider to around 250 ppm. Notice the values updating on the LCD (Page 1) and Blynk (V4).
  - *Observation:* Note that the values update on Blynk every 3 seconds (telemetry rate) and update on the local LCD every 500 ms. The moving average filter smoothing prevents sudden spikes from throwing the system into error.

---

## ⚠️ Step 3: Low Salt Warning & Critical Alert
* **Action 3.1:** Click the **Ultrasonic Sensor** in Wokwi and move the slider to **62 cm** (which represents ~25% salt remaining).
  - *Expected Result:* The yellow LED (`PIN_LED_YELLOW`) turns **solid ON**. Blynk dashboard updates the Active Alert field (V7) to `LOW SALT WARNING`.
* **Action 3.2:** Move the slider to **78 cm** (which represents <10% salt remaining - critical depletion).
  - *Expected Result:* The yellow LED (`PIN_LED_YELLOW`) begins **blinking**. Blynk updates (V7) to `CRITICAL LOW SALT`. The Device Health Score (V8) drops by 40% (down to 60%).

---

## 🛡️ Step 4: Remote Regeneration Safety Checks
* **Action 4.1: Attempt Regeneration with Critical Alert**
  - Click the **Manual Regen** button (V6) on the Blynk Dashboard while the salt level is critically low.
  - *Expected Result:* The buzzer makes a **short double-beep warning** (pattern 2). The Blynk switch automatically resets back to `0` (OFF) immediately. The console logs: `[REGEN_BLOCKED] Salt level critically low`. Regeneration is successfully blocked.
* **Action 4.2: Restore Salt and Block with Low Pressure**
  - Drag the Ultrasonic Sensor distance back to **10 cm** (100% salt).
  - Drag the **Pressure Potentiometer** down to **12 PSI** (below the 15 PSI threshold).
  - Trigger **Manual Regen** (V6) on Blynk.
  - *Expected Result:* Double-beep warning. Blynk switch resets to `0`. Console logs: `[REGEN_BLOCKED] Inlet pressure too low`. Regeneration is successfully blocked.
* **Action 4.3: Block on Battery Backup**
  - Drag the Pressure Potentiometer back to **50 PSI**.
  - Toggle the **Slide Switch (GPIO 19)** to **OFF / Slide to Left** (Backup Battery mode).
  - *Expected Result:* The green LED remains ON. Blynk active alert shows `RUNNING ON BATTERY` or `BATTERY BACKUP`.
  - Trigger **Manual Regen** (V6) on Blynk.
  - *Expected Result:* Double-beep warning. Blynk switch resets to `0`. Console logs: `[REGEN_BLOCKED] Battery backup mode active`. Regeneration blocked to conserve backup battery.

---

## 🔄 Step 5: Successful Regeneration Cycle
* **Action 5.1: Start Regeneration**
  - Slide the **Power Switch** back to the right (Mains AC Power). Ensure Pressure is at 50 PSI, TDS is at 150 ppm, and Salt is at 100%.
  - Trigger **Manual Regen** (V6) on Blynk or slide the TDS potentiometer to **450 ppm** and wait 10 seconds.
  - *Expected Result:*
    - FSM enters `STATE_REGEN_RUNNING` (State 3).
    - Green LED turns OFF. Blue LED (`PIN_LED_BLUE`) begins blinking.
    - LCD displays `REGENERATION...` and shows the current active stage.
    - The valve servo motor rotates to **45 degrees** (Backwash position).
* **Action 5.2: Observe the 4-Stage Cycle Progression**
  - Ensure the **Flow Potentiometer** is adjusted to a positive flow (>2.0 L/min) within the first 4 seconds of Backwash.
  - **Stage 1 (Backwash - 10s):** Servo at 45°, Blue LED blinks fast. LCD: `1. BACKWASH`.
  - **Stage 2 (Brine Draw - 15s):** Servo at 90°, Blue LED blinks slowly. LCD: `2. BRINE DRAW`. (Notice the Salt level simulated value decreases on the dashboard during this stage).
  - **Stage 3 (Fast Rinse - 10s):** Servo at 135°, Blue LED blinks fast. LCD: `3. FAST RINSE`.
  - **Stage 4 (Refill - 10s):** Servo at 180°, Blue LED turns solid ON. LCD: `4. BRINE REFILL`.
  - **Completion:** After Stage 4, FSM returns to `STATE_MONITORING`. The servo motor rotates back to **0 degrees** (Service). The blue LED turns OFF and the green LED turns back ON. TDS value reset to **85 ppm** (fully soft water) and filters refresh.

---

## 🚨 Step 6: Critical Fault Trigger & Reset
* **Action 6.1: Trigger Fault via Flow Interruption in Backwash**
  - Initiate a new regeneration cycle.
  - As soon as **Stage 1: Backwash** starts, drag the **Flow Potentiometer** to **0 L/min** (simulating a pump block or line blockage). Wait 4 seconds.
  - *Expected Result:*
    - FSM transitions to `STATE_FAULT` (State 4).
    - Green and Blue LEDs turn OFF. Red LED (`PIN_LED_RED`) turns solid ON.
    - The buzzer sounds a **pulsing alarm** (pattern 1).
    - LCD displays: `!! FAULT !!` on Line 1, and `NO FLOW IN BACKW` on Line 2.
    - The valve servo immediately resets to **0 degrees** (bypass/service position) for safety.
    - Blynk dashboard shows State (V0) = `FAULT`, Alert (V7) = `FAULT: NO FLOW IN BACKWASH`, and Health Score drops.
* **Action 6.2: Attempt a Blind Reset (Fails)**
  - Keep the Flow Potentiometer at **0 L/min** (fault condition not yet resolved). Click the **Reset Fault** button (V9) on Blynk.
  - *Expected Result:* The controller re-reads live sensors and blocks the reset. The alarm keeps ringing and the red LED stays ON. The console logs one of the following, depending on which sensor is still unsafe:
    - `[FAULT_RESET_FAILED] Cannot reset: Pressure still critically low` — if pressure is also low.
    - `[FAULT_RESET_FAILED] Cannot reset: Salt critically low` — if salt is also depleted.
  - Note: The flow check does not gate the reset directly — the fault must be cleared by restoring pressure above 15 PSI and salt above 10% before the reset is accepted.
* **Action 6.3: Resolve Issue and Successfully Reset**
  - Drag the Flow Potentiometer back to normal flow (> 5 L/min). Ensure pressure is normal.
  - Click **Reset Fault** (V9) on Blynk.
  - *Expected Result:* The FSM successfully transitions back to `STATE_MONITORING`. The red LED turns OFF, the buzzer stops, the green LED turns ON, and the LCD resumes normal page rotation. The console logs `[SYSTEM] Fault successfully cleared by operator`.
