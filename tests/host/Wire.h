#pragma once
#include <cassert>
#include <deque>
#include <vector>
#include "Arduino.h"

inline void delayMicroseconds(unsigned) {}

class TwoWire {
 public:
  std::deque<int> replies;
  std::vector<std::vector<uint8_t>> transactions;
  std::vector<uint8_t> bytes;
  int failByte = -1;
  uint8_t nack = 0;
  uint8_t expectedAddress = 0x70;
  void beginTransmission(uint8_t address) {
    assert(address == expectedAddress);
    bytes.clear();
  }
  unsigned write(uint8_t v) {
    if (static_cast<int>(bytes.size()) == failByte) return 0;
    bytes.push_back(v);
    return 1;
  }
  uint8_t endTransmission(bool = true) {
    transactions.push_back(bytes);
    return nack;
  }
  uint8_t requestFrom(uint8_t address, uint8_t count) {
    assert(address == expectedAddress);
    return replies.size() < count ? replies.size() : count;
  }
  int available() const { return replies.size(); }
  int read() {
    if (replies.empty()) return -1;
    int x = replies.front();
    replies.pop_front();
    return x;
  }
};
extern TwoWire Wire;
