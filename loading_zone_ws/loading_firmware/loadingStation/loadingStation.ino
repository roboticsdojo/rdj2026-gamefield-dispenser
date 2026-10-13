#include "config.h"
#include "servo1.h"
#include "servo2.h"
#include "servo3.h"
#include "serial_protocols.h"

void setup() {
  Serial.begin(SERIAL_BAUD);

  servo1Begin();
  servo2Begin();
  servo3Begin();

  serialProtocolBegin();
  Serial.println(F("READY loadingStation"));
}

void loop() {
  servo1Update();
  servo2Update();
  servo3Update();
  serialProtocolUpdate();
}
