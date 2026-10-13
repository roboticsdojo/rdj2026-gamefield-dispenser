#pragma once
#include <Arduino.h>

// ---------- Serial ----------
#define SERIAL_BAUD      115200
#define SERIAL_BUF_SIZE  16

// ---------- Servo pins (PWM pins on the Mega, change to match wiring) ----------
#define SERVO1_PIN       9
#define SERVO2_PIN       10
#define SERVO3_PIN       11

// ---------- Angles ----------
#define SERVO_MIN_ANGLE  0
#define SERVO_MAX_ANGLE  180

// Angle each servo starts at, and returns to after the last compartment
#define SERVO1_HOME      0
#define SERVO2_HOME      0
#define SERVO3_HOME      0

// ---------- Compartment stepping ----------
// Each plain command (q / w / e) moves the servo to the next angle below.
// After the last one it waits SERVO_RESET_DELAY_MS, then returns to HOME.
// Tune these angles to line up with your 4 compartments.
#define SERVO_NUM_STEPS        4
const int SERVO_STEP_ANGLES[SERVO_NUM_STEPS] = {45, 90, 135, 180};
#define SERVO_RESET_DELAY_MS   800

// ---------- Command letters ----------
#define CMD_SERVO1       'q'
#define CMD_SERVO2       'w'
#define CMD_SERVO3       'e'
