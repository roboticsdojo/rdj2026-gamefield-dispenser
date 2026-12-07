#include "tune.h"
#include "config.h"
#include "servo1.h"
#include "servo2.h"
#include "servo3.h"
#include "pot1.h"
#include "pot2.h"
#include "pot3.h"

#define NUM_SERVOS 3

static const char CMD_KEYS[NUM_SERVOS] = {CMD_SERVO1, CMD_SERVO2, CMD_SERVO3};
static const int  STARTS[NUM_SERVOS]   = {SERVO1_START_ANGLE, SERVO2_START_ANGLE, SERVO3_START_ANGLE};
static const int* const STEPS[NUM_SERVOS] = {SERVO1_STEP_ANGLES, SERVO2_STEP_ANGLES, SERVO3_STEP_ANGLES};

static bool          _potsOn = POT_TUNING_DEFAULT;
static unsigned long _lastPrint = 0;
static int           _pending[NUM_SERVOS] = {-1, -1, -1};      // angle waiting to be printed
static int           _marks[NUM_SERVOS][SERVO_NUM_STEPS + 1];  // -1 = not marked
static uint8_t       _next[NUM_SERVOS] = {0, 0, 0};

void tuneBegin() {
  pot1Begin();
  pot2Begin();
  pot3Begin();
  for (int i = 0; i < NUM_SERVOS; i++)
    for (int j = 0; j <= SERVO_NUM_STEPS; j++) _marks[i][j] = -1;
}

void tuneUpdate() {
  pot1Update();
  pot2Update();
  pot3Update();
  if (!_potsOn) return;

  if (pot1Moved()) { servo1Write(pot1Angle()); _pending[0] = servo1Angle(); }
  if (pot2Moved()) { servo2Write(pot2Angle()); _pending[1] = servo2Angle(); }
  if (pot3Moved()) { servo3Write(pot3Angle()); _pending[2] = servo3Angle(); }

  if (millis() - _lastPrint >= POT_PRINT_INTERVAL_MS) {
    for (int i = 0; i < NUM_SERVOS; i++) {
      if (_pending[i] >= 0) {
        Serial.print(F("POT "));
        Serial.print(CMD_KEYS[i]);
        Serial.print(' ');
        Serial.println(_pending[i]);
        _pending[i] = -1;
      }
    }
    _lastPrint = millis();
  }
}

void tuneSetPots(bool on) {
  if (on) { pot1Sync(); pot2Sync(); pot3Sync(); }   // so enabling never moves a servo
  _potsOn = on;
}

bool tunePotsOn() {
  return _potsOn;
}

int tuneMark(int servoIdx, int slot, int angle) {
  if (servoIdx < 0 || servoIdx >= NUM_SERVOS) return -2;
  if (slot < 0) {
    if (_next[servoIdx] > SERVO_NUM_STEPS) return -1;
    slot = _next[servoIdx];
  } else if (slot > SERVO_NUM_STEPS) {
    return -2;
  }
  _marks[servoIdx][slot] = angle;
  _next[servoIdx] = slot + 1;
  return slot;
}

static int valueFor(int idx, int slot) {
  if (_marks[idx][slot] >= 0) return _marks[idx][slot];
  return (slot == 0) ? STARTS[idx] : STEPS[idx][slot - 1];   // unmarked: keep old value
}

void tuneDump() {
  int unmarked = 0;
  for (int i = 0; i < NUM_SERVOS; i++)
    for (int j = 0; j <= SERVO_NUM_STEPS; j++)
      if (_marks[i][j] < 0) unmarked++;

  Serial.println(F("// ---- paste into tuned_angles.h (replace the old values) ----"));
  if (unmarked > 0) {
    Serial.print(F("// NOTE: "));
    Serial.print(unmarked);
    Serial.println(F(" slot(s) not marked, old values kept"));
  }
  for (int i = 0; i < NUM_SERVOS; i++) {
    Serial.print(F("#define SERVO"));
    Serial.print(i + 1);
    Serial.print(F("_START_ANGLE   "));
    Serial.println(valueFor(i, 0));
  }
  for (int i = 0; i < NUM_SERVOS; i++) {
    Serial.print(F("const int SERVO"));
    Serial.print(i + 1);
    Serial.print(F("_STEP_ANGLES[SERVO_NUM_STEPS] = {"));
    for (int j = 1; j <= SERVO_NUM_STEPS; j++) {
      Serial.print(valueFor(i, j));
      if (j < SERVO_NUM_STEPS) Serial.print(F(", "));
    }
    Serial.println(F("};"));
  }
  Serial.println(F("// ---- end ----"));
}