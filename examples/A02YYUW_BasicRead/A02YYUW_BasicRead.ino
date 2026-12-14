/*
 * A02YYUW_BasicRead.ino — UART ultrasonic (DYP A02 family)
 *
 * Serial = Serial Monitor @ 115200
 * Sensor TX -> MCU RX at 9600: UNO R4 D0, NUCLEO-F446RE/F303RE/G071RB D2 (PA10, USART1).
 * NUCLEO-F767ZI uses D0 (PG9, USART6). Leave D1 (PG14) unconnected.
 * Verify the module TX logic level and the board RX input rating; use
 * level shifting where required for a reseller variant.
 * Connect grounds. For the DFRobot SEN0311, leave module RX disconnected
 * for processed output or tie it low for real-time output. It is a mode
 * input, not a UART command input; do not wire it to MCU TX.
 * NUCLEO-F446RE: Serial uses ST-LINK's USART2; D8 (PA9) is reserved here
 * as USART1 TX but should not be connected to the sensor.
 * Reference: https://wiki.dfrobot.com/sen0311/docs/21651
 */

#include <DiFinders.h>

A02YYUW sonar;

#if defined(ARDUINO_NUCLEO_F767ZI)
Uart sonarSerial(PG9, PG14);
#define A02YYUW_SENSOR_SERIAL sonarSerial
#elif defined(ARDUINO_NUCLEO_F446RE) || defined(ARDUINO_NUCLEO_F303RE) || defined(ARDUINO_NUCLEO_G071RB)
Uart sonarSerial(PA10, PA9);  // STM32duino constructor: RX, TX.
#define A02YYUW_SENSOR_SERIAL sonarSerial
#elif defined(HAVE_HWSERIAL1) || defined(SERIAL_PORT_HARDWARE1)
#define A02YYUW_SENSOR_SERIAL Serial1
#endif

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 3000) {
    delay(10);
  }

#if defined(A02YYUW_SENSOR_SERIAL)
  A02YYUW_SENSOR_SERIAL.begin(9600);
  sonar.begin(A02YYUW_SENSOR_SERIAL);
  Serial.println(F("A02YYUW ready"));
#else
  Serial.println(F("Select an available hardware UART for the sensor."));
#endif
}

void loop() {
#if !defined(A02YYUW_SENSOR_SERIAL)
  delay(1000);
  return;
#endif

  RangeReading r = sonar.read();
  if (r.status == SensorStatus::Ok || r.status == SensorStatus::OutOfRange) {
    Serial.print(F("distance_mm="));
    Serial.println(r.distanceMm);
  } else {
    Serial.print(F("status="));
    Serial.println(static_cast<uint8_t>(r.status));
  }
  delay(120);
}
