#pragma once
#include <Arduino.h>

// ---------- Serial ----------
#define SERIAL_BAUD      115200
#define SERIAL_BUF_SIZE  16

// ---------- Servo pins (PWM pins on the Mega, change to match wiring) ----------
#define SERVO1_PIN       9
#define SERVO2_PIN       10
#define SERVO3_PIN       11

// ---------- Limits ----------
#define SERVO_MIN_ANGLE  0
#define SERVO_MAX_ANGLE  180

// ======================= TUNING =======================
// How to tune each servo from the serial monitor / picocom:
//   q90   -> servo 1 straight to 90 degrees (w90 = servo 2, e90 = servo 3)
//   Find the angle for the start position and for each compartment,
//   write them below, re-upload, then check with the plain letter (q, w, e).

// Start angle per servo: power-up position, the position 'h' goes to, and
// where the servo returns to after the last compartment.
#define SERVO1_START_ANGLE   0
#define SERVO2_START_ANGLE   0
#define SERVO3_START_ANGLE   0

// Compartment angles per servo, in the order they are visited.
// One key press moves to the next angle; after the last one the servo waits
// SERVO_RESET_DELAY_MS and returns to its start angle.
#define SERVO_NUM_STEPS      3
const int SERVO1_STEP_ANGLES[SERVO_NUM_STEPS] = {60, 120, 180};
const int SERVO2_STEP_ANGLES[SERVO_NUM_STEPS] = {60, 120, 180};
const int SERVO3_STEP_ANGLES[SERVO_NUM_STEPS] = {60, 120, 180};

#define SERVO_RESET_DELAY_MS 800   // hold on the last compartment before returning
// ======================================================

// ---------- Command letters ----------
#define CMD_SERVO1       'q'
#define CMD_SERVO2       'w'
#define CMD_SERVO3       'e'