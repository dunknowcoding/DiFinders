#pragma once

#include <Arduino.h>
#include <Wire.h>
#include "../../core/DiFindersDiagnostics.h"

namespace DiFinders {

// DFRobot SEN0304 Gravity I2C. Both published tables list the same ID
// and version bytes, so the caller selects the documented carrier revision.
class Urm09Sensor {
 public:
  enum class Revision : uint8_t { V1, V3 };
  static constexpr uint8_t kDefaultAddress = 0x11;

  // Start Wire on the desired board pins before calling begin().
  bool begin(Revision revision, TwoWire& wire = Wire, uint8_t address = kDefaultAddress) {
    configured_ = false;
    last_ = RangeReading{};
    error_ = 0;
    if (address < 0x08 || address > 0x77 ||
        (revision != Revision::V1 && revision != Revision::V3)) return false;
    bus_ = &wire;
    address_ = address;
    uint8_t id = 0;
    if (!readBytes(0x01, &id, 1) || id != 0x01) return false;
    // Passive mode. V1 selects 500 cm. V3 removed range selection.
    configured_ = writeByte(0x07, revision == Revision::V1 ? 0x20 : 0x00);
    return configured_;
  }

  bool ready() const { return configured_; }
  uint8_t lastBusError() const { return error_; }
  const RangeReading& lastReading() const { return last_; }

  RangeReading read() {
    last_ = RangeReading{};
    last_.timestampMs = millis();
    if (!ready()) return last_;
    last_.status = SensorStatus::Error;
    // Trigger exactly once. Wait as in the manufacturer's passive example.
    if (!writeByte(0x08, 0x01)) return last_;
    delay(100);
    uint8_t bytes[2];
    if (!readBytes(0x03, bytes, 2)) return last_;
    const uint16_t cm = (static_cast<uint16_t>(bytes[0]) << 8) | bytes[1];
    last_.rawValue = cm;
    if (cm < 2 || cm > 500) {
      last_.status = SensorStatus::OutOfRange;
    } else {
      last_.distanceMm = cm * 10U;
      last_.status = SensorStatus::Ok;
    }
    return last_;
  }

  uint16_t millimeters() { return read().distanceMm; }

  SensorProbe probe() const {
    SensorProbe result;
    result.kind = SensorKind::Range;
    result.busType = SensorBusType::I2c;
    result.address = address_;
    result.configured = ready();
    if (ready()) result.deviceId = 0x01;
    return result;
  }

  SelfTestReport selfTest() {
    const auto sample = read();
    SelfTestReport report;
    report.status = sample.status;
    report.value = sample.distanceMm;
    report.passed = sample.valid();
    return report;
  }

  SensorHealth health() const {
    return makeHealth(ready(), SensorBusType::I2c, last_.status, error_, last_.distanceMm);
  }

 private:
  bool finish(bool queued) {
    error_ = bus_->endTransmission();
    if (!queued && !error_) error_ = 1;
    return error_ == 0;
  }

  bool writeByte(uint8_t reg, uint8_t value) {
    bus_->beginTransmission(address_);
    return finish(bus_->write(reg) == 1 && bus_->write(value) == 1);
  }

  bool readBytes(uint8_t reg, uint8_t* dst, uint8_t count) {
    bus_->beginTransmission(address_);
    if (!finish(bus_->write(reg) == 1)) return false;
    if (bus_->requestFrom(address_, count) != count) {
      while (bus_->available() > 0) bus_->read();
      error_ = 4;
      return false;
    }
    for (uint8_t i = 0; i < count; ++i) {
      const int value = bus_->read();
      if (value < 0) {
        error_ = 4;
        return false;
      }
      dst[i] = static_cast<uint8_t>(value);
    }
    return true;
  }

  TwoWire* bus_ = nullptr;
  uint8_t address_ = kDefaultAddress;
  uint8_t error_ = 0;
  bool configured_ = false;
  RangeReading last_;
};

}  // namespace DiFinders
