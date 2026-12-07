#pragma once
#include <Arduino.h>

// ---------- Serial ----------
#define SERIAL_BAUD      115200
#define SERIAL_BUF_SIZE  16

// ---------- Servo pins (PWM pins on the Mega, change to match wiring) ----------
#define SERVO1_PIN       9
#define SERVO2_PIN       10
#define SERVO3_PIN       11

// ---------- Potentiometer pins (analog inputs on the Mega) ----------
// Wire each pot: one outer leg to 5V, other outer leg to GND, middle leg (wiper) to the pin.
#define POT1_PIN         A0      // controls servo 1 (q)
#define POT2_PIN         A1      // controls servo 2 (w)
#define POT3_PIN         A2      // controls servo 3 (e)

// ---------- Limits ----------
#define SERVO_MIN_ANGLE  0
#define SERVO_MAX_ANGLE  180

// ---------- Pot tuning ----------
// 1 = pots drive the servos from power-up, 0 = pots ignored until you type 'p'.
// Keep 0 for the real dispenser (and whenever the pots are not wired: floating
// analog pins read noise and would make the servos twitch).
#define POT_TUNING_DEFAULT      0
#define POT_DEADBAND            8     // ADC counts (of 1023) a pot must move before it counts
#define POT_PRINT_INTERVAL_MS   150   // max rate of "POT q 87" lines while turning a pot
#define ADC_MAX                 1023

// Compartments per servo. If you change this, change the number of values in
// each *_STEP_ANGLES array in tuned_angles.h to match.
#define SERVO_NUM_STEPS      3

#define SERVO_RESET_DELAY_MS 800   // hold on the last compartment before returning

// Start + compartment angles live in their own file so you can paste into it.
#include "tuned_angles.h"

// ---------- Command letters ----------
#define CMD_SERVO1       'q'
#define CMD_SERVO2       'w'
#define CMD_SERVO3       'e'
