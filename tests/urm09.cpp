#include "../src/families/ultrasonic/Urm09Sensor.h"
using namespace DiFinders;
TwoWire Wire;
static uint32_t now;
uint32_t millis() { return now; }
void delay(uint32_t ms) { now += ms; }

int main() {
  using Revision = Urm09Sensor::Revision;
  Urm09Sensor sensor;
  assert(sensor.read().status == SensorStatus::NotReady);
  for (auto rev : {Revision::V1, Revision::V3}) {
    TwoWire bus;
    bus.expectedAddress = 0x11;
    bus.replies = {0x01};
    assert(sensor.begin(rev, bus));
    assert(bus.transactions.size() == 2);
    assert(bus.transactions[0] == std::vector<uint8_t>({1}));
    const uint8_t cfg = rev == Revision::V1 ? 0x20 : 0;
    assert(bus.transactions[1] == std::vector<uint8_t>({7, cfg}));
    for (uint16_t cm : {0, 1, 2, 100, 500, 501, 6576, 65535}) {
      bus.replies = {cm >> 8, cm & 255};
      const auto start = now;
      const auto n = bus.transactions.size();
      const auto r = sensor.read();
      assert(now - start == 100 && bus.transactions.size() == n + 2);
      assert(bus.transactions[n] == std::vector<uint8_t>({8, 1}));
      assert(bus.transactions[n+1] == std::vector<uint8_t>({3}));
      assert(r.rawValue == cm && r.valid() == (cm >= 2 && cm <= 500));
      assert(r.distanceMm == (r.valid() ? cm * 10 : 0));
    }
    bus.replies = {0};
    assert(sensor.read().status == SensorStatus::Error && !bus.available());
    bus.replies = {0, -1};
    assert(sensor.read().status == SensorStatus::Error);
    bus.failByte = 1;
    const auto count = bus.transactions.size();
    assert(!sensor.read().valid() && bus.transactions.size() == count + 1);
    bus.failByte = -1;
    bus.nack = 2;
    const auto absent = sensor.read();
    assert(!absent.valid() && absent.distanceMm == 0 && absent.rawValue == 0);
    assert(sensor.lastBusError() == 2);
    bus.nack = 0;
    bus.replies = {0, 10};
    const auto recovered = sensor.selfTest();
    assert(recovered.passed && recovered.value == 100 && sensor.lastBusError() == 0);
    bus.replies = {0x11};
    const auto before = bus.transactions.size();
    assert(!sensor.begin(rev, bus) && !sensor.ready());
    assert(bus.transactions.size() == before + 1);  // Wrong ID, no config.
    assert(!sensor.begin(rev, bus, 0x78));
    bus.expectedAddress = 0x12;
    bus.replies = {0x01};
    assert(sensor.begin(rev, bus, 0x12) && sensor.probe().address == 0x12);
  }
}
