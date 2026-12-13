#pragma once
#include <stdint.h>

#define F(text) text
class Print {
public:
  template<class T> void print(const T&) {}
  template<class T> void println(const T&) {}
};
uint32_t millis();
void delay(uint32_t ms);
