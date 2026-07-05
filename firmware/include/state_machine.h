#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include "config.h"

// --- FUNCTION DECLARATIONS ---
void handleStateMachine();
void executeRegenerationCycle();
bool performRegenPreChecks(bool verbose);
void applySafetyAction();

#endif // STATE_MACHINE_H
