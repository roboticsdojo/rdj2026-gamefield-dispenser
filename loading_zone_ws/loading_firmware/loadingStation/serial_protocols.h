#pragma once
#include <Arduino.h>

// Line-based ASCII protocol, newline terminated.
//
//   q      -> servo 1 moves to its NEXT compartment angle (w = servo 2, e = servo 3).
//             After the last compartment it returns to its start angle by itself.
//   qh     -> servo 1 goes to its start angle and the step counter resets
//   q90    -> servo 1 straight to 90 degrees (tuning); step counter resets
//
// Replies:
//   STEP q 2 90       servo 1 moved to compartment 2 (angle 90)
//   RESET q 0         servo 1 returned to its start angle after the last compartment (async)
//   HOME q 0          servo 1 is at its start angle (reply to 'qh')
//   OK q 90           manual angle accepted
//   ERR BUSY q        servo 1 still holding on the last compartment
//   ERR UNKNOWN_CMD | ERR BAD_ARGS | ERR OVERFLOW

void serialProtocolBegin();
void serialProtocolUpdate();   // call every loop()