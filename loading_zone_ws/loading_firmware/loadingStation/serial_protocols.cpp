#include "serial_protocols.h"
#include "config.h"
#include "servo1.h"
#include "servo2.h"
#include "servo3.h"

static char    _buf[SERIAL_BUF_SIZE];
static uint8_t _len = 0;
static bool    _overflow = false;

void serialProtocolBegin() {
  _len = 0;
  _overflow = false;
}

static void replyStep(char cmd, int step, int angle) {
  if (step == 0) {
    Serial.print(F("ERR BUSY "));
    Serial.println(cmd);
    return;
  }
  Serial.print(F("STEP "));
  Serial.print(cmd);
  Serial.print(' ');
  Serial.print(step);
  Serial.print(' ');
  Serial.println(angle);
}

static void replyAngle(const __FlashStringHelper* tag, char cmd, int angle) {
  Serial.print(tag);
  Serial.print(' ');
  Serial.print(cmd);
  Serial.print(' ');
  Serial.println(angle);
}

static void handleLine(char* line) {
  char cmd = tolower(line[0]);
  char* arg = line + 1;

  if (cmd != CMD_SERVO1 && cmd != CMD_SERVO2 && cmd != CMD_SERVO3) {
    Serial.println(F("ERR UNKNOWN_CMD"));
    return;
  }

  // Plain letter: step to the next compartment
  if (*arg == '\0') {
    int step;
    if      (cmd == CMD_SERVO1) { step = servo1Step(); replyStep(cmd, step, servo1Angle()); }
    else if (cmd == CMD_SERVO2) { step = servo2Step(); replyStep(cmd, step, servo2Angle()); }
    else                        { step = servo3Step(); replyStep(cmd, step, servo3Angle()); }
    return;
  }

  // Letter + 'h': go to the start angle
  if ((arg[0] == 'h' || arg[0] == 'H') && arg[1] == '\0') {
    int angle;
    if      (cmd == CMD_SERVO1) { servo1Home(); angle = servo1Angle(); }
    else if (cmd == CMD_SERVO2) { servo2Home(); angle = servo2Angle(); }
    else                        { servo3Home(); angle = servo3Angle(); }
    replyAngle(F("HOME"), cmd, angle);
    return;
  }

  // Letter + number: manual angle (tuning)
  for (char* p = arg; *p; ++p) {
    if (!isDigit(*p)) { Serial.println(F("ERR BAD_ARGS")); return; }
  }
  int angle = constrain(atoi(arg), SERVO_MIN_ANGLE, SERVO_MAX_ANGLE);

  if      (cmd == CMD_SERVO1) servo1Write(angle);
  else if (cmd == CMD_SERVO2) servo2Write(angle);
  else                        servo3Write(angle);

  replyAngle(F("OK"), cmd, angle);
}

void serialProtocolUpdate() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;

    if (c == '\n') {
      if (_overflow)      Serial.println(F("ERR OVERFLOW"));
      else if (_len > 0) { _buf[_len] = '\0'; handleLine(_buf); }
      _len = 0;
      _overflow = false;
    } else if (_len < SERIAL_BUF_SIZE - 1) {
      _buf[_len++] = c;
    } else {
      _overflow = true;
    }
  }

  // async notice when a servo has returned to its start angle
  if (servo1ResetDone()) replyAngle(F("RESET"), CMD_SERVO1, servo1Angle());
  if (servo2ResetDone()) replyAngle(F("RESET"), CMD_SERVO2, servo2Angle());
  if (servo3ResetDone()) replyAngle(F("RESET"), CMD_SERVO3, servo3Angle());
}