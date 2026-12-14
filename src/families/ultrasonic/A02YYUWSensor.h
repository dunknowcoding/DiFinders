#pragma once

#include <Arduino.h>
#include <Stream.h>

#include "../../core/DiFindersTypes.h"
#include "../../core/DiFindersDiagnostics.h"

namespace DiFinders {

class A02YYUWSensor {
 public:
  A02YYUWSensor() = default;
  explicit A02YYUWSensor(Stream& serial) { begin(serial); }

  void begin(Stream& serial) {
    serial_ = &serial;
    lastReading_ = RangeReading{};
    lastFrameTimestampMs_ = 0;
    rxIndex_ = 0;
  }

  bool ready() const {
    return serial_ != nullptr;
  }

  void setTimeout(uint16_t timeoutMs) {
    timeoutMs_ = timeoutMs;
  }

  RangeReading read() {
    RangeReading reading;
    reading.timestampMs = millis();
    if (!ready()) {
      reading.status = SensorStatus::NotReady;
      lastReading_ = reading;
      return reading;
    }

    uint8_t frame[4] = {0, 0, 0, 0};
    if (!readFrame(frame)) {
      reading.status = SensorStatus::Timeout;
      lastReading_ = reading;
      return reading;
    }

    uint8_t checksum = static_cast<uint8_t>(frame[0] + frame[1] + frame[2]);
    if (frame[0] != 0xFF || checksum != frame[3]) {
      reading.status = SensorStatus::Error;
      reading.rawValue = static_cast<uint16_t>((static_cast<uint16_t>(frame[1]) << 8) | frame[2]);
      lastReading_ = reading;
      return reading;
    }

    reading.distanceMm = static_cast<uint16_t>((static_cast<uint16_t>(frame[1]) << 8) | frame[2]);
    reading.rawValue = reading.distanceMm;
    reading.status = (reading.distanceMm < minimumMm_ || reading.distanceMm > maximumMm_)
                         ? SensorStatus::OutOfRange : SensorStatus::Ok;
    lastReading_ = reading;
    return reading;
  }

  uint16_t millimeters() {
    return read().distanceMm;
  }

  SensorProbe probe() const {
    SensorProbe info;
    info.kind = SensorKind::Range;
    info.busType = SensorBusType::Uart;
    info.configured = ready();
    return info;
  }

  SelfTestReport selfTest() {
    SelfTestReport report;
    report.passed = ready();
    report.status = ready() ? SensorStatus::Ok : SensorStatus::NotReady;
    report.value = lastReading_.distanceMm;
    return report;
  }

  const RangeReading& lastReading() const {
    return lastReading_;
  }

  uint32_t lastFrameTimestampMs() const {
    return lastFrameTimestampMs_;
  }

  uint16_t frameErrorCount() const {
    return frameErrorCount_;
  }

  uint16_t droppedFrameCount() const {
    return droppedFrameCount_;

  }

  uint8_t lastBusError() const { return 0; }

  void flushRx() {
    rxIndex_ = 0;
    while (serial_ != nullptr && serial_->available() > 0) {
      serial_->read();
    }
  }

  uint32_t faultCount() const { return frameErrorCount_ + droppedFrameCount_; }

  SensorHealth health() const {
    return makeHealth(ready(), probe().busType, lastReading_.status, 0, lastReading_.distanceMm, faultCount());
  }
 protected:
  A02YYUWSensor(uint16_t minimumMm, uint16_t maximumMm, uint16_t timeoutMs)
      : timeoutMs_(timeoutMs), minimumMm_(minimumMm), maximumMm_(maximumMm) {}

 private:
  bool readFrame(uint8_t* frame) {
    const uint32_t start = millis();
    bool haveFrame = false;
    while (true) {
      while (serial_->available() > 0) {
        // A busy UART may never let the inner loop drain.
        if (expired(start)) return haveFrame;
        const int byte = serial_->read();
        if (byte < 0) break;
        const uint8_t value = static_cast<uint8_t>(byte);
        // A short poll timeout can split a frame. After a long gap, the
        // next header must not serve as a stale packet's checksum.
        const uint32_t now = millis();
        const uint32_t gapLimit = timeoutMs_ > 350 ? timeoutMs_ : 350;
        if (rxIndex_ && now - lastByteMs_ > gapLimit) rxIndex_ = 0;
        if (rxIndex_ == 0 && value != 0xFF) continue;
        lastByteMs_ = now;

        rxFrame_[rxIndex_++] = value;
        if (rxIndex_ < sizeof(rxFrame_)) continue;

        const uint8_t checksum = static_cast<uint8_t>(rxFrame_[0] + rxFrame_[1] + rxFrame_[2]);
        if (checksum == rxFrame_[3]) {
          for (uint8_t i = 0; i < sizeof(rxFrame_); ++i) frame[i] = rxFrame_[i];
          if (haveFrame) ++droppedFrameCount_;
          haveFrame = true;
          lastFrameTimestampMs_ = millis();
          // A valid checksum can equal 0xFF; it still belongs to this frame.
          rxIndex_ = 0;
        } else {
          ++frameErrorCount_;
          // Only rejected bytes can contain a candidate for resynchronization.
          uint8_t next = 1;
          while (next < sizeof(rxFrame_) && rxFrame_[next] != 0xFF) ++next;
          rxIndex_ = 0;
          for (; next < sizeof(rxFrame_); ++next) rxFrame_[rxIndex_++] = rxFrame_[next];
        }
      }

      if (haveFrame) return true;
      if (expired(start)) return false;
      delay(1);
    }
  }

  bool expired(uint32_t start) const {
    return timeoutMs_ > 0 && (millis() - start) > timeoutMs_;
  }

  Stream* serial_ = nullptr;
  uint8_t rxFrame_[4] = {};
  uint8_t rxIndex_ = 0;
  uint16_t timeoutMs_ = 150;
  uint16_t minimumMm_ = 1;
  uint16_t maximumMm_ = UINT16_MAX;
  uint16_t frameErrorCount_ = 0;
  uint16_t droppedFrameCount_ = 0;
  uint32_t lastByteMs_ = 0;
  uint32_t lastFrameTimestampMs_ = 0;
  RangeReading lastReading_;
};

// Opt-in DFRobot SEN0313. Keep the generic UART aliases unchanged.
class Sen0313Sensor : public A02YYUWSensor {
 public:
  Sen0313Sensor() : A02YYUWSensor(280, 7500, 350) {}
  explicit Sen0313Sensor(Stream& serial) : Sen0313Sensor() { begin(serial); }
};

}  // namespace DiFinders
