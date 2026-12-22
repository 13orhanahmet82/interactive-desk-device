#include <Arduino.h>
#include "Distance.h"

// Enable only after connecting the optional hardware described in docs.
#ifndef USE_PIEZO
#define USE_PIEZO 0
#endif
#ifndef USE_SERVO
#define USE_SERVO 0
#endif
#if USE_SERVO
#include <Servo.h>
Servo pointer;
#endif

const byte GREEN_PIN = 2, YELLOW_PIN = 3, RED_PIN = 4;
const byte PIEZO_PIN = 6, TRIG_PIN = 7, ECHO_PIN = 8, SERVO_PIN = 9;
desk::Tracker tracker;
uint32_t lastPing = 0;

void setup() {
  Serial.begin(9600);
  pinMode(TRIG_PIN, OUTPUT);
  digitalWrite(TRIG_PIN, LOW);
  pinMode(ECHO_PIN, INPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(YELLOW_PIN, OUTPUT);
  pinMode(RED_PIN, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
#if USE_PIEZO
  pinMode(PIEZO_PIN, OUTPUT);
#endif
#if USE_SERVO
  pointer.attach(SERVO_PIN);
  pointer.write(90);
#endif
}

uint32_t measureEcho() {
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  return pulseIn(ECHO_PIN, HIGH, 30000UL);
}

void displayZone(desk::Zone zone) {
  digitalWrite(GREEN_PIN, zone == desk::Far);
  digitalWrite(YELLOW_PIN, zone == desk::Middle);
  digitalWrite(RED_PIN, zone == desk::Near);
  digitalWrite(LED_BUILTIN, zone == desk::Missing);
#if USE_SERVO
  pointer.write(zone == desk::Far ? 30 : (zone == desk::Near ? 150 : 90));
#endif
#if USE_PIEZO
  static bool active = false;
  static uint32_t lastBeep = 0;
  const uint32_t now = millis();
  if (zone == desk::Near) {
    if (!active || desk::elapsed(now, lastBeep, 400)) {
      tone(PIEZO_PIN, 1800, 80);
      lastBeep = now;
    }
  } else if (active) {
    noTone(PIEZO_PIN);
  }
  active = zone == desk::Near;
#endif
}

void loop() {
  const uint32_t now = millis();
  if (!desk::elapsed(now, lastPing, 100)) return;
  lastPing = now;
  const uint32_t echo = measureEcho();
  const desk::Reading reading = tracker.sample(echo);
  displayZone(reading.zone);
  // Protocol DB1: ping time (ms), raw pulse (us), filtered range (mm), zone.
  Serial.print(F("DB1,"));
  Serial.print(now);
  Serial.print(',');
  Serial.print(echo);
  Serial.print(',');
  Serial.print(reading.mm);
  Serial.print(',');
  Serial.println("XNMF"[reading.zone]);
}
