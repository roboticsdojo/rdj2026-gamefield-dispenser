#pragma once
#include <Arduino.h>

void servo1Begin();
void servo1Write(int angle);   // manual move (clamped); also resets the step counter
int  servo1Angle();            // last commanded angle
int  servo1Step();             // advance to next compartment: returns 1..N, or 0 if busy resetting
void servo1Update();           // call every loop(): handles the auto-reset to home
bool servo1ResetDone();        // true once after the auto-reset finishes
