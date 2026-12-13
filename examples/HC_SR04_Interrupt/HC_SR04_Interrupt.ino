/*
 * HC_SR04_Interrupt.ino
 *
 * HC-SR04 ranging with echo-pin CHANGE interrupts instead of pulseIn().
 * Sequence: startPing() -> wait takeEchoEvent() -> completePing().
 *
 * Wiring: Trig -> MY_TRIG, Echo -> MY_ECHO (5V tolerant board recommended).
 */

#include <DiFinders.h>

#define MY_TRIG DF_PIN_TRIG
#define MY_ECHO DF_PIN_ECHO

HC_SR04 sonar(MY_TRIG, MY_ECHO);

void setup() {
  Serial.begin(115200);
  Serial.println(F("HC_SR04 interrupt echo"));
  sonar.attachEchoInterrupt(DF_IRQ_CHANGE);
}

void loop() {
  sonar.startPing();
  unsigned long waitStart = millis();
  while (!sonar.takeEchoEvent()) {
    if ((millis() - waitStart) > 35UL) {
      Serial.println(F("echo timeout"));
      delay(120);
      return;
    }
  }
  RangeReading reading = sonar.completePing();
  if (reading.valid()) {
    Serial.print(F("distance_mm="));
    Serial.println(reading.distanceMm);
  } else {
    Serial.print(F("status="));
    Serial.println(static_cast<uint8_t>(reading.status));
  }
  delay(120);
}
