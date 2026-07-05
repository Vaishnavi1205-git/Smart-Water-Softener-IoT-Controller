#ifndef SENSORS_H
#define SENSORS_H

// --- FUNCTION DECLARATIONS ---
void initSensors();
void readSensors();

// Resets the moving average filter buffers to specific values.
// Called by state_machine.cpp after a successful regeneration cycle
// to immediately reflect post-regen sensor readings without waiting
// for the N-sample window to naturally flush out stale values.
// NOTE: tdsHistory[] and saltHistory[] are static (file-scoped) inside
// sensors.cpp. This function is the ONLY safe cross-unit way to reset them.
void resetFilterBuffers(int tdsVal, float saltVal);

#endif // SENSORS_H
