#pragma once
// =====================================================================
//  TUNED ANGLES  -  the one place you paste your final angles.
//
//  Workflow:
//    1. Tune with the serial monitor (q95, w45 ...) or the pots.
//    2. Mark each angle you like:  qm = start angle, then qm = compartment 1,
//       qm = compartment 2 ...  (same for w and e).
//    3. Type  d  - the board prints this whole block, ready to paste.
//    4. Replace everything below this banner with that output, re-upload.
//
//  SERVO_NUM_STEPS (compartments per servo) is set in config.h.
// =====================================================================

// Start angle per servo: power-up position, where 'h' goes, and where the
// servo returns to after its last compartment.
#define SERVO1_START_ANGLE   0
#define SERVO2_START_ANGLE   0
#define SERVO3_START_ANGLE   0

// Compartment angles per servo, in the order they are visited.
const int SERVO1_STEP_ANGLES[SERVO_NUM_STEPS] = {60, 120, 180};
const int SERVO2_STEP_ANGLES[SERVO_NUM_STEPS] = {60, 120, 180};
const int SERVO3_STEP_ANGLES[SERVO_NUM_STEPS] = {60, 120, 180};