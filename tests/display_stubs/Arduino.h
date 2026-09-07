// Host substitutes for the Arduino APIs used by hardware/epaper_display.cpp.
#pragma once
#include <cstdint>
#include <cstdio>
inline uint32_t millis() { return 0; }
struct TestSerial {
  template<typename... Args> void printf(const char *format, Args... args) { std::printf(format, args...); }
  void print(const char *message) { std::fputs(message, stdout); }
  void println(const char *message) { std::puts(message); }
  void flush() {}
};
inline TestSerial Serial;

inline struct { int getFreeHeap() { return 0; } int getFreeStack() { return 0; } } rp2040;
