#pragma once
#include <Arduino.h>

void servo2Begin();
void servo2Write(int angle);   // manual move (clamped); also resets the step counter
int  servo2Angle();            // last commanded angle
int  servo2Step();             // advance to next compartment: returns 1..N, or 0 if busy resetting
void servo2Update();           // call every loop(): handles the auto-reset to home
bool servo2ResetDone();        // true once after the auto-reset finishes
