/*
 * VL53L0X_Interrupt.ino
 *
 * VL53L0X continuous ranging with optional GPIO1 wired to MY_TOF_INT.
 * On interrupt (or dataReady), readIfReady() avoids blocking waits.
 *
 * I2C: SDA/SCL + 3.3V. Connect sensor GPIO1 to MY_TOF_INT if available.
 */

#include <DiFinders.h>
#include <Wire.h>

#define MY_TOF_ADDR DF_ADDR_VL53L0X
#define MY_TOF_INT DF_PIN_TOF_INT

VL53L0X tofSensor;

void setup() {
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(100000);
  Serial.println(F("VL53L0X interrupt"));
  if (!tofSensor.begin(Wire, MY_TOF_ADDR)) {
    Serial.println(F("init failed"));
    while (1) {
      delay(500);
    }
  }
  tofSensor.setTimeout(500);
  tofSensor.startContinuous(50);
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
