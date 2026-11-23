#include "config.h"
#include "servo1.h"
#include "servo2.h"
#include "servo3.h"
#include "pot1.h"
#include "pot2.h"
#include "pot3.h"
#include "tune.h"
#include "serial_protocols.h"

void setup() {
  Serial.begin(SERIAL_BAUD);

  servo1Begin();
  servo2Begin();
  servo3Begin();

  tuneBegin();   // starts the pots too

  serialProtocolBegin();
  Serial.println(F("READY loadingStation"));
}

void loop() {
  servo1Update();
  servo2Update();
  servo3Update();
  tuneUpdate();
  serialProtocolUpdate();
}