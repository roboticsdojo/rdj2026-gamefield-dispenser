#pragma once
#include <Arduino.h>

void tuneBegin();                 // call once in setup(), after the servos
void tuneUpdate();                // call every loop(): pots -> servos, rate-limited prints

void tuneSetPots(bool on);        // enable/disable pot control (no servo jump on enable)
bool tunePotsOn();

// Record a servo's current angle. slot 0 = start angle, 1..SERVO_NUM_STEPS = compartments.
// slot < 0 -> next free slot. Returns the slot used, -1 if all slots are full, -2 if slot invalid.
int  tuneMark(int servoIdx, int slot, int angle);

void tuneDump();                  // print a paste-ready block for tuned_angles.h