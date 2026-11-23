#include "pot2.h"
#include "config.h"

static int  _filt = 0;        // smoothed reading
static int  _applied = 0;     // last position reported as a move
static bool _moved = false;

void pot2Begin() {
  pinMode(POT2_PIN, INPUT);
  _filt = analogRead(POT2_PIN);
  _applied = _filt;
  _moved = false;
}

void pot2Update() {
  int raw = analogRead(POT2_PIN);
  _filt = (_filt * 3 + raw + 2) / 4;             // light smoothing
  if (abs(_filt - _applied) >= POT_DEADBAND) {   // ignore ADC jitter
    _applied = _filt;
    _moved = true;
  }
}

bool pot2Moved() {
  bool m = _moved;
  _moved = false;
  return m;
}

int pot2Angle() {
  return map(_applied, 0, ADC_MAX, SERVO_MIN_ANGLE, SERVO_MAX_ANGLE);
}

int pot2Raw() {
  return _applied;
}

void pot2Sync() {
  _applied = _filt;
  _moved = false;
}