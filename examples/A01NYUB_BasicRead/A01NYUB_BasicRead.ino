/*
 * DFRobot SEN0313 A01NYUB, 9600 8N1. Power at 3.3 V on Nucleo.
 * Connect GND and module TX to the selected RX input. Leave module RX
 * floating for processed output. Do not connect the controller TX.
 * F303RE, G071RB, F446RE use D2 (PA10). F767ZI uses D0 (PG9).
 * https://wiki.dfrobot.com/sen0313/docs/20019
 */
#include <DiFinders.h>

SEN0313 sonar;

#if defined(ARDUINO_NUCLEO_F767ZI)
Uart sonarSerial(PG9, PG14);
#define SEN0313_SENSOR_SERIAL sonarSerial
#elif defined(ARDUINO_NUCLEO_F446RE) || defined(ARDUINO_NUCLEO_F303RE) || defined(ARDUINO_NUCLEO_G071RB)
Uart sonarSerial(PA10, PA9);  // STM32duino constructor: RX, TX.
#define SEN0313_SENSOR_SERIAL sonarSerial
#elif defined(HAVE_HWSERIAL1) || defined(SERIAL_PORT_HARDWARE1)
#define SEN0313_SENSOR_SERIAL Serial1
#endif

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 3000) {
    delay(10);
  }

#if defined(SEN0313_SENSOR_SERIAL)
  SEN0313_SENSOR_SERIAL.begin(9600);
  sonar.begin(SEN0313_SENSOR_SERIAL);
  Serial.println(F("SEN0313 ready"));
#else
  Serial.println(F("Select an available hardware UART for the sensor."));
#endif
}

void loop() {
#if !defined(SEN0313_SENSOR_SERIAL)
  delay(1000);
  return;
#endif

  RangeReading r = sonar.read();
  if (r.valid()) {
    Serial.print(F("distance_mm="));
    Serial.println(r.distanceMm);
  } else {
    Serial.print(F("status="));
    Serial.println(static_cast<uint8_t>(r.status));
  }
  delay(120);
}
