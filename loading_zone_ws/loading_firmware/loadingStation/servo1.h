#pragma once
#include <Arduino.h>

void servo1Begin();
void servo1Write(int angle);   // manual move (clamped); resets the step counter
void servo1Home();             // go to the start angle and reset the step counter
int  servo1Angle();            // last commanded angle
int  servo1Step();             // next compartment: returns 1..N, or 0 if busy resetting
void servo1Update();           // call every loop(): auto-return to the start angle
bool servo1ResetDone();        // true once after the auto-return finishes