/*
 * DFRobot SEN0304 Gravity I2C, V3.0 board.
 * Select Revision::V1 below for the marked V1.0 board.
 * C to SCL, D to SDA, common GND. Use 3.3 V logic and supply on Nucleo.
 * This example does not apply to the analog or trigger/echo URM09.
 */
#include <DiFinders.h>

URM09 sonar;
const URM09::Revision revision = URM09::Revision::V3;

void setup() {
  Serial.begin(115200);
  Wire.begin();
  if (!sonar.begin(revision)) {
    Serial.println(F("Check SEN0304 identity, address and I2C wiring."));
    return;
  }
  delay(100);
}

void loop() {
  if (sonar.ready()) {
    const RangeReading sample = sonar.read();
    if (sample.valid()) {
      Serial.print(F("distance_mm="));
      Serial.println(sample.distanceMm);
    } else {
      Serial.print(F("status="));
      Serial.println(static_cast<uint8_t>(sample.status));
    }
  }
  delay(100);
}
