#include "servo1.h"
#include "config.h"
#include <Servo.h>

static Servo         _servo;
static int           _angle = SERVO1_START_ANGLE;
static uint8_t       _step = 0;            // 0 = at the start angle
static bool          _resetPending = false;
static bool          _resetDone = false;
static unsigned long _t0 = 0;

static void moveTo(int angle) {
  _angle = constrain(angle, SERVO_MIN_ANGLE, SERVO_MAX_ANGLE);
  _servo.write(_angle);
}

void servo1Begin() {
  _servo.attach(SERVO1_PIN);
  moveTo(SERVO1_START_ANGLE);
  _step = 0;
}

void servo1Write(int angle) {
  moveTo(angle);
  _step = 0;
  _resetPending = false;
}

void servo1Home() {
  moveTo(SERVO1_START_ANGLE);
  _step = 0;
  _resetPending = false;
}

int servo1Angle() {
  return _angle;
}

int servo1Step() {
  if (_resetPending) return 0;             // still holding on the last compartment
  _step++;
  moveTo(SERVO1_STEP_ANGLES[_step - 1]);
  if (_step >= SERVO_NUM_STEPS) {
    _resetPending = true;
    _t0 = millis();
  }
  return _step;
}

void servo1Update() {
  if (_resetPending && millis() - _t0 >= SERVO_RESET_DELAY_MS) {
    moveTo(SERVO1_START_ANGLE);
    _step = 0;
    _resetPending = false;
    _resetDone = true;
  }
}

bool servo1ResetDone() {
  bool d = _resetDone;
  _resetDone = false;
  return d;
}