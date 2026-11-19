#include "servo3.h"
#include "config.h"
#include <Servo.h>

static Servo         _servo;
static int           _angle = SERVO3_START_ANGLE;
static uint8_t       _step = 0;            // 0 = at the start angle
static bool          _resetPending = false;
static bool          _resetDone = false;
static unsigned long _t0 = 0;

static void moveTo(int angle) {
  _angle = constrain(angle, SERVO_MIN_ANGLE, SERVO_MAX_ANGLE);
  _servo.write(_angle);
}

void servo3Begin() {
  _servo.attach(SERVO3_PIN);
  moveTo(SERVO3_START_ANGLE);
  _step = 0;
}

void servo3Write(int angle) {
  moveTo(angle);
  _step = 0;
  _resetPending = false;
}

void servo3Home() {
  moveTo(SERVO3_START_ANGLE);
  _step = 0;
  _resetPending = false;
}

int servo3Angle() {
  return _angle;
}

int servo3Step() {
  if (_resetPending) return 0;             // still holding on the last compartment
  _step++;
  moveTo(SERVO3_STEP_ANGLES[_step - 1]);
  if (_step >= SERVO_NUM_STEPS) {
    _resetPending = true;
    _t0 = millis();
  }
  return _step;
}

void servo3Update() {
  if (_resetPending && millis() - _t0 >= SERVO_RESET_DELAY_MS) {
    moveTo(SERVO3_START_ANGLE);
    _step = 0;
    _resetPending = false;
    _resetDone = true;
  }
}

bool servo3ResetDone() {
  bool d = _resetDone;
  _resetDone = false;
  return d;
}