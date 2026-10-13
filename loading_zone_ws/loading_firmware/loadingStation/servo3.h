#pragma once
#include <Arduino.h>

void servo3Begin();
void servo3Write(int angle);   // manual move (clamped); also resets the step counter
int  servo3Angle();            // last commanded angle
int  servo3Step();             // advance to next compartment: returns 1..N, or 0 if busy resetting
void servo3Update();           // call every loop(): handles the auto-reset to home
bool servo3ResetDone();        // true once after the auto-reset finishes
