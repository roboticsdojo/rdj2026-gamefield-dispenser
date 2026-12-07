#pragma once
#include <Arduino.h>

// Line-based ASCII protocol, newline terminated.
//
//   q      -> servo 1 moves to its NEXT compartment angle (w = servo 2, e = servo 3).
//             After the last compartment it returns to its start angle by itself.
//   qh     -> servo 1 goes to its start angle and the step counter resets
//   q90    -> servo 1 straight to 90 degrees (tuning); step counter resets
//
// Tuning helpers:
//   qm     -> mark servo 1's CURRENT angle: 1st mark = start angle, then compartment 1, 2, ...
//   qm2    -> mark it into slot 2 explicitly (0 = start, 1..N = compartments); overwrites
//   d      -> dump a paste-ready block for tuned_angles.h with everything marked so far
//   p      -> toggle pot control on/off (turning a pot moves its servo)
//   ?      -> print the current angle of all three servos
//
// Replies:
//   STEP q 2 90       servo 1 moved to compartment 2 (angle 90)
//   RESET q 0         servo 1 returned to its start angle after the last compartment (async)
//   HOME q 0          servo 1 is at its start angle (reply to 'qh')
//   OK q 90           manual angle accepted
//   MARK q 1 95       servo 1: slot 1 (compartment 1) recorded as 95
//   POT q 87          servo 1 moved to 87 because pot 1 was turned (rate limited)
//   POT ON | POT OFF  reply to 'p'
//   ANGLE q 90        reply to '?', one line per servo
//   ERR BUSY q        servo 1 still holding on the last compartment
//   ERR FULL q        all slots of servo 1 already marked (use qmN to overwrite one)
//   ERR BAD_SLOT | ERR UNKNOWN_CMD | ERR BAD_ARGS | ERR OVERFLOW

void serialProtocolBegin();
void serialProtocolUpdate();   // call every loop()