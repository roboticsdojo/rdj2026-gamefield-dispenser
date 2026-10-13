#pragma once
#include <Arduino.h>

// Line-based ASCII protocol, newline terminated.
//
//   q      -> servo 1 moves to its NEXT compartment (1..4, then auto-reset to 0)
//   w      -> same for servo 2
//   e      -> same for servo 3
//
//   q90    -> servo 1 straight to 90 degrees (manual / calibration, resets step count)
//   w45    -> servo 2 straight to 45 degrees
//   e180   -> servo 3 straight to 180 degrees
//
// Replies:
//   STEP q 2 90       servo 1 moved to compartment 2 (angle 90)
//   RESET q 0         servo 1 finished its auto-reset to home (async)
//   OK q 90           manual angle accepted
//   ERR BUSY q        servo still holding on last compartment before reset
//   ERR UNKNOWN_CMD | ERR BAD_ARGS | ERR OVERFLOW

void serialProtocolBegin();
void serialProtocolUpdate();   // call every loop()
