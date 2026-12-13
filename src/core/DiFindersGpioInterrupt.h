#pragma once

#include <Arduino.h>

namespace DiFinders {

// Arduino cores use different edge values. Keep the public names, but
// pass the native constants to the core, including typed PinStatus APIs.
#if defined(ARDUINO_ARCH_ESP32)
#define DF_IRQ_LOW ONLOW
#define DF_IRQ_HIGH ONHIGH
#else
#define DF_IRQ_LOW LOW
#define DF_IRQ_HIGH HIGH
#endif
#define DF_IRQ_CHANGE CHANGE
#define DF_IRQ_FALLING FALLING
#define DF_IRQ_RISING RISING

/**
 * One GPIO interrupt line. Use one static instance per IRQ pin in the sketch.
 * The ISR must call gpioInterruptIsr(&yourLine) from a plain function (AVR-safe).
 */
class GpioInterruptLine {
 public:
  void arm() {
    pending_ = false;
    armed_ = true;
  }

  void disarm() {
    armed_ = false;
    pending_ = false;
  }

  void notifyFromIsr() {
    if (armed_) {
      pending_ = true;
    }
  }

  bool takeEvent() {
    if (!pending_) {
      return false;
    }
    pending_ = false;
    return true;
  }

  bool pending() const {
    return pending_;
  }

 private:
  volatile bool pending_ = false;
  volatile bool armed_ = false;
};

inline void gpioInterruptIsr(GpioInterruptLine* line) {
  if (line != nullptr) {
    line->notifyFromIsr();
  }
}

inline void attachGpioInterrupt(uint8_t pin, void (*isrFn)(), GpioInterruptLine& line, uint8_t mode) {
  line.arm();
#if defined(ARDUINO_ARCH_RENESAS) || defined(ARDUINO_ARCH_RP2040) || \
    defined(ARDUINO_ARCH_SAMD) || defined(ARDUINO_ARCH_ZEPHYR) || defined(ARDUINO_ARCH_STM32)
  attachInterrupt(digitalPinToInterrupt(pin), isrFn, static_cast<PinStatus>(mode));
#else
  attachInterrupt(digitalPinToInterrupt(pin), isrFn, mode);
#endif
}

inline void detachGpioInterrupt(uint8_t pin) {
  detachInterrupt(digitalPinToInterrupt(pin));
}

}  // namespace DiFinders
