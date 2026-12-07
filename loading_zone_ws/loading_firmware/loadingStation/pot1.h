#pragma once
#include <Arduino.h>

void pot1Begin();
void pot1Update();    // call every loop(): reads + smooths the pot
bool pot1Moved();     // true once each time the pot moved past the deadband
int  pot1Angle();     // pot position mapped to SERVO_MIN_ANGLE..SERVO_MAX_ANGLE
int  pot1Raw();       // last accepted raw reading, 0..1023
void pot1Sync();      // accept the current position without reporting a move