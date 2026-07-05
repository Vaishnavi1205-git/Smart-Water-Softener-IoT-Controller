# Blynk Virtual Pin Mapping Reference

This document acts as the definitive register of the Virtual Pin assignments used by the **Smart Water Softener IoT Controller MVP** firmware to interact with the Blynk cloud platform.

---

## Datastream Virtual Pins Registration

| Virtual Pin | Symbol/Parameter Name | Data Type | Units | Direction | Rationale & Safety Constraints |
| :---: | :--- | :---: | :---: | :---: | :--- |
| **V0** | `currentState` | String | - | Device -> Cloud | Identifies the finite state machine condition: `IDLE`, `MONITORING`, `REGEN_REQUIRED`, `REGEN_RUNNING`, `FAULT`. Used for diagnostic tracking. |
| **V1** | `waterFlow` | Double | L/min | Device -> Cloud | Water flow rate measured by the line flowmeter. Critical for detecting flow rate drops and verifying circulation during the Backwash phase. |
| **V2** | `waterPressure` | Double | PSI | Device -> Cloud | System line pressure. Monitored to raise warnings (<15 PSI blocks regeneration, zero pressure forces safety fault shutdowns). |
| **V3** | `saltLevel` | Double | % | Device -> Cloud | Salt height level measured by ultrasonic sensor. Triggers low salt warning (<25%) and blocks regeneration (<10%). |
| **V4** | `tdsValue` | Integer | ppm | Device -> Cloud | Total Dissolved Solids. Quality metric used to declare when a regeneration cycle is required (>=400 ppm). |
| **V5** | `powerIsMain` | String | - | Device -> Cloud | Indicates power state (main AC power vs. backup battery). Used to restrict battery discharge by blocking heavy regeneration cycles. |
| **V6** | `manualRegenRequest` | Integer (0/1) | - | Bi-directional | Command toggle switch. Writes from Cloud are validated against safety conditions. Resets immediately on command rejection. |
| **V7** | `currentAlert` | String | - | Device -> Cloud | Visual summary of current critical alert or active diagnostic warnings. Displayed in high-priority banners. |
| **V8** | `healthScore` | Integer (0-100) | % | Device -> Cloud | Computed health metric evaluating cumulative wear and tear (TDS, pressure leaks, power anomalies, and salt depleting). |
| **V9** | `resetFault` | Integer (0/1) | - | Cloud -> Device | operator override command to clear a FAULT state. Only succeeds if physical conditions (pressure/salt) have recovered. |
| **V10** | `lastUpdatedTime` | String | - | Device -> Cloud | Formatted local time string synchronized with pool.ntp.org servers. Shows the operator exactly how fresh the data is. |
| **V11** | `terminalWidget` | String | - | Device -> Cloud | Terminal log feed. Receives a chronological event log history string directly from the device firmware. |
