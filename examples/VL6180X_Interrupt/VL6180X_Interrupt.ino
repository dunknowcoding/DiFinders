/*
 * VL6180X_Interrupt.ino
 *
 * VL6180X (TOF050) with GPIO interrupt on MY_TOF_INT and readIfReady().
 * configureDefault() already sets interrupt-friendly GPIO config.
 */

#include <DiFinders.h>
#include <Wire.h>

#define MY_TOF_ADDR DF_ADDR_VL6180X
#define MY_TOF_INT DF_PIN_TOF_INT

VL6180X tofSensor;

void setup() {
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(100000);
  Serial.println(F("VL6180X interrupt"));
  if (!tofSensor.begin(Wire, MY_TOF_ADDR)) {
    Serial.println(F("init failed"));
    while (1) {
      delay(500);
    }
  }
  tofSensor.configureDefault();
  tofSensor.setTimeout(500);
  tofSensor.startContinuous(100);
  tofSensor.attachDataReadyPin(MY_TOF_INT, DF_IRQ_FALLING);
}

void loop() {
  RangeReading reading;
  if (tofSensor.takeDataReadyEvent() || tofSensor.dataReady()) {
    if (tofSensor.readIfReady(reading)) {
      if (reading.valid()) {
        Serial.print(F("distance_mm="));
        Serial.println(reading.distanceMm);
      } else {
        Serial.print(F("status="));
        Serial.println(static_cast<uint8_t>(reading.status));
      }
    }
  }
  delay(5);
}
