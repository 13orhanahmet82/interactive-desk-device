#pragma once
#include "Arduino.h"
class Servo {
public:
  void attach(int pin) { assert(pin == 9); }
  void write(int deg) { angle = deg; }
};
