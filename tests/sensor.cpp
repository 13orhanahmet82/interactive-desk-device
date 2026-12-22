#include "Arduino.h"
#include "../SensorTest/SensorTest.ino"
int main() {
  setup();
  pulseUs = 1160;
  loop();
  pulseUs = 0;
  loop();
  assert(Serial.data.str() == "20.0 cm\nGecerli olcum yok\n");
  assert(pings == 2 && clockMs == 400);
}
