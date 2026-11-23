#include "pot1.h"
#include "config.h"

static int  _filt = 0;        // smoothed reading
static int  _applied = 0;     // last position reported as a move
static bool _moved = false;

void pot1Begin() {
  pinMode(POT1_PIN, INPUT);
  _filt = analogRead(POT1_PIN);
  _applied = _filt;
  _moved = false;
}

void pot1Update() {
  int raw = analogRead(POT1_PIN);
  _filt = (_filt * 3 + raw + 2) / 4;             // light smoothing
  if (abs(_filt - _applied) >= POT_DEADBAND) {   // ignore ADC jitter
    _applied = _filt;
    _moved = true;
  }
}

bool pot1Moved() {
  bool m = _moved;
  _moved = false;
  return m;
}

int pot1Angle() {
  return map(_applied, 0, ADC_MAX, SERVO_MIN_ANGLE, SERVO_MAX_ANGLE);
}

int pot1Raw() {
  return _applied;
}

void pot1Sync() {
  _applied = _filt;
  _moved = false;
}