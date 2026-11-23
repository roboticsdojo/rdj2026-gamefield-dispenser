#pragma once
#include <Arduino.h>

void pot3Begin();
void pot3Update();    // call every loop(): reads + smooths the pot
bool pot3Moved();     // true once each time the pot moved past the deadband
int  pot3Angle();     // pot position mapped to SERVO_MIN_ANGLE..SERVO_MAX_ANGLE
int  pot3Raw();       // last accepted raw reading, 0..1023
void pot3Sync();      // accept the current position without reporting a move