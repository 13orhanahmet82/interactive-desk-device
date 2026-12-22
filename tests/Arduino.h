#pragma once
#include <iomanip>
#include <cstdint>
#include <sstream>
#include <cassert>
using byte = uint8_t;
constexpr int HIGH = 1, LOW = 0, INPUT = 0, OUTPUT = 1, LED_BUILTIN = 13;
#define F(x) x
static uint32_t clockMs, pulseUs;
static unsigned pings, beeps, stops;
static int pins[14], modes[14], angle;
struct SerialStub {
  std::ostringstream data;
  void begin(int rate) { assert(rate == 9600); }
  template<class T> void print(T value) { data << value; }
  void print(float value, int digits) { data << std::fixed << std::setprecision(digits) << value; }
  template<class T> void println(T value) { data << value << '\n'; }
} Serial;
inline uint32_t millis() { return clockMs; }
inline void pinMode(int pin, int mode) { modes[pin] = mode; }
inline void digitalWrite(int pin, int val) { assert(modes[pin] == OUTPUT); pins[pin] = val; }
inline void delayMicroseconds(int us) { assert((us == 10 && pins[7]) || (us == 2 && !pins[7])); }
inline void delay(int ms) { clockMs += ms; }
inline uint32_t pulseIn(int pin, int state, uint32_t timeout) {
  assert(pin == 8 && state == HIGH && timeout == 30000 && !pins[7]);
  ++pings;
  return pulseUs;
}
inline void tone(int pin, int hz, int ms) { assert(pin==6 && hz==1800 && ms==80); ++beeps; }
inline void noTone(int pin) { assert(pin == 6); ++stops; }
