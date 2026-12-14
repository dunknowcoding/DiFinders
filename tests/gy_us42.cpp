#include "../src/families/ultrasonic/GyUs42I2cSensor.h"
using namespace DiFinders;
TwoWire Wire;
uint32_t millis() { return 0; }
void delay(uint32_t) {}

int main() {
  GyUs42I2cSensor sensor;
  sensor.begin();
  Wire.replies = {0x19, 0xb0};  // 6576 cm used to wrap to a plausible 224 mm.
  auto r = sensor.read();
  assert(!r.valid() && r.rawValue == 6576 && r.distanceMm == 0);
  Wire.replies = {0, 20};
  assert(sensor.read().distanceMm == 200);
  Wire.replies = {2, 208};
  assert(sensor.read().distanceMm == 7200);
  Wire.replies = {2, 209};
  assert(sensor.read().status == SensorStatus::OutOfRange);
  Wire.replies = {0, 0};
  assert(sensor.read().status == SensorStatus::Timeout);
  Wire.replies = {0, -1};
  assert(sensor.read().status == SensorStatus::Error && sensor.lastBusError() != 0);
  Wire.replies = {0};
  assert(sensor.read().status == SensorStatus::Timeout);
  Wire.replies = {0, 25};
  Wire.failByte = 0;
  assert(sensor.read().status == SensorStatus::Error);
  assert(Wire.available() == 2);
  Wire.failByte = 1;
  assert(!sensor.changeAddress(0x71));
  assert(sensor.probe().address == 0x70);
}
