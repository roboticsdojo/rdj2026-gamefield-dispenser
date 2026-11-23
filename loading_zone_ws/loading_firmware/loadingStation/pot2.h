#pragma once
#include <Arduino.h>

void pot2Begin();
void pot2Update();    // call every loop(): reads + smooths the pot
bool pot2Moved();     // true once each time the pot moved past the deadband
int  pot2Angle();     // pot position mapped to SERVO_MIN_ANGLE..SERVO_MAX_ANGLE
int  pot2Raw();       // last accepted raw reading, 0..1023
void pot2Sync();      // accept the current position without reporting a move