#pragma once
#include <Arduino.h>

void servo2Begin();
void servo2Write(int angle);   // manual move (clamped); resets the step counter
void servo2Home();             // go to the start angle and reset the step counter
int  servo2Angle();            // last commanded angle
int  servo2Step();             // next compartment: returns 1..N, or 0 if busy resetting
void servo2Update();           // call every loop(): auto-return to the start angle
bool servo2ResetDone();        // true once after the auto-return finishes