#pragma once
#include <Arduino.h>

void servo3Begin();
void servo3Write(int angle);   // manual move (clamped); resets the step counter
void servo3Home();             // go to the start angle and reset the step counter
int  servo3Angle();            // last commanded angle
int  servo3Step();             // next compartment: returns 1..N, or 0 if busy resetting
void servo3Update();           // call every loop(): auto-return to the start angle
bool servo3ResetDone();        // true once after the auto-return finishes