// Run from repository root: c++ -std=c++11 -Wall -Wextra -Werror -Itests/host tests/a02yyuw_frames.cpp -o /tmp/a02yyuw && /tmp/a02yyuw
#include "../src/families/ultrasonic/A02YYUWSensor.h"
#include <array>
#include <cassert>
#include <deque>

static uint32_t now;
uint32_t millis() { return now; }
void delay(uint32_t ms) { now += ms; }

struct FakeSerial : Stream {
  std::deque<uint8_t> bytes;
  int available() override { return static_cast<int>(bytes.size()); }
  int read() override {
    if (bytes.empty()) return -1;
    const int b = bytes.front();
    bytes.pop_front();
    return b;
  }
};

static std::array<uint8_t, 4> frame(uint16_t distance) {
  const uint8_t hi = static_cast<uint8_t>(distance >> 8), lo = static_cast<uint8_t>(distance);
  return {{0xFF, hi, lo, static_cast<uint8_t>(0xFF + hi + lo)}};
}

int main() {
  // No data, then a valid packet after an interrupted one. FF 01 FF
  // happens to accept FF (the next header) as its checksum for 511 mm.
  {
    now = UINT32_MAX - 180;
    FakeSerial port;
    DiFinders::Sen0313Sensor sensor(port);
    const auto initial = frame(7500);
    port.bytes.assign(initial.begin(), initial.end());
    assert(sensor.read().distanceMm == 7500);
    port.bytes = {0xFF, 1, 0xFF};
    assert(sensor.read().status == DiFinders::SensorStatus::Timeout);
    assert(!sensor.lastReading().valid() && sensor.lastReading().distanceMm == 0);
    const auto fresh = frame(280);
    port.bytes.assign(fresh.begin(), fresh.end());
    assert(sensor.read().distanceMm == 280);
    // The suffix alone must not complete an old frame after a long gap.
    port.bytes = {0xFF, 0x03};
    assert(sensor.read().status == DiFinders::SensorStatus::Timeout);
    port.bytes = {0xE8, 0xEA};
    assert(sensor.read().status == DiFinders::SensorStatus::Timeout);
    port.bytes = {0x22, 0xFF, 3, 0xE8, 0x00, 0x17, 0x42};
    port.bytes.insert(port.bytes.end(), fresh.begin(), fresh.end());
    assert(sensor.millimeters() == 280 && sensor.frameErrorCount() == 1);
    FakeSerial replacement;
    sensor.begin(replacement);
    assert(!sensor.lastReading().valid() && sensor.lastFrameTimestampMs() == 0);
    assert(sensor.read().status == DiFinders::SensorStatus::Timeout);
    replacement.bytes.assign(initial.begin(), initial.end());
    assert(sensor.read().distanceMm == 7500);
  }
  {
    // Keep available() positive for much longer than the read budget.
    struct Busy : Stream {
      int remaining = 200;
      int available() override { return remaining; }
      int read() override { --remaining; delay(1); return 0x33; }
    } noise;
    DiFinders::Sen0313Sensor sensor(noise);
    sensor.setTimeout(5);
    const uint32_t start = now;
    assert(sensor.read().status == DiFinders::SensorStatus::Timeout);
    assert(now - start <= 7 && noise.remaining > 0);
  }
  {
    FakeSerial port;
    DiFinders::Sen0313Sensor outdoor(port);
    for (uint16_t mm : {0, 279, 280, 1953, 7500, 7501, 65535}) {
      const auto packet = frame(mm);
      port.bytes.assign(packet.begin(), packet.end());
      const auto reading = outdoor.read();
      assert(reading.rawValue == mm);
      assert(reading.valid() == (mm >= 280 && mm <= 7500));
    }
    const uint32_t start = now;
    assert(outdoor.read().status == DiFinders::SensorStatus::Timeout);
    assert(now - start >= 300 && now - start < 400);
    DiFinders::A02YYUWSensor generic(port);
    const auto close = frame(100);
    port.bytes.assign(close.begin(), close.end());
    assert(generic.read().valid());
  }
  const auto late = frame(1953);
  const auto split = frame(1000);
  for (uint16_t n = 511; n <= 4500; n += 255) {
    FakeSerial serial;
    DiFinders::A02YYUWSensor sensor(serial);
    const auto early = frame(n);
    assert(early[3] == 0xFF);
    serial.bytes.insert(serial.bytes.end(), early.begin(), early.end());
    serial.bytes.insert(serial.bytes.end(), late.begin(), late.end());
    const auto reading = sensor.read();
    assert(reading.valid() && reading.distanceMm == 1953);
    assert(sensor.droppedFrameCount() == 1 && sensor.frameErrorCount() == 0);
  }
  for (int cut = 1; cut <= 3; ++cut) {
    FakeSerial serial;
    DiFinders::A02YYUWSensor sensor(serial);
    sensor.setTimeout(1);
    serial.bytes.insert(serial.bytes.end(), late.begin(), late.end());
    serial.bytes.insert(serial.bytes.end(), split.begin(), split.begin() + cut);
    assert(sensor.read().distanceMm == 1953);
    assert(sensor.read().status == DiFinders::SensorStatus::Timeout);
    serial.bytes.insert(serial.bytes.end(), split.begin() + cut, split.end());
    const auto reading = sensor.read();
    assert(reading.valid() && reading.distanceMm == 1000);
    assert(sensor.droppedFrameCount() == 0 && sensor.frameErrorCount() == 0);
  }
  FakeSerial serial;
  DiFinders::A02YYUWSensor sensor(serial);
  sensor.setTimeout(1);
  serial.bytes = {0xFF, 0x01, 0xFF, 0x03, 0xE8, 0xEA};
  assert(sensor.read().distanceMm == 1000);
  assert(sensor.frameErrorCount() == 1);

  serial.bytes = {0xFF, 0x03};
  assert(sensor.read().status == DiFinders::SensorStatus::Timeout);
  sensor.flushRx();
  serial.bytes = {0xE8, 0xEA};
  assert(sensor.read().status == DiFinders::SensorStatus::Timeout);
  serial.bytes = {0xFF, 0x03};
  assert(sensor.read().status == DiFinders::SensorStatus::Timeout);
  FakeSerial replacement;
  sensor.begin(replacement);
  replacement.bytes = {0xE8, 0xEA};
  assert(sensor.read().status == DiFinders::SensorStatus::Timeout);
}
