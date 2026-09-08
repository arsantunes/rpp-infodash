// Minimal Arduino substitutes for exercising production API and refresh code.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <utility>

class String {
public:
  String() = default;
  String(const char *s) : value_(s ? s : "") {}
  String(std::string s) : value_(std::move(s)) {}
  explicit String(int n) : value_(std::to_string(n)) {}
  const char *c_str() const { return value_.c_str(); }
  size_t length() const { return value_.size(); }
  bool concat(const char *s) { value_ += s; return true; }
  String substring(size_t start, size_t end) const { return value_.substr(start, end - start); }
  int toInt() const { return std::atoi(c_str()); }
  bool endsWith(const char *suffix) const {
    const size_t n = std::strlen(suffix);
    return length() >= n && value_.compare(length() - n, n, suffix) == 0;
  }
  String &operator+=(const String &s) { value_ += s.value_; return *this; }
  friend String operator+(const String &a, const String &b) { return a.value_ + b.value_; }
  friend bool operator==(const String &a, const String &b) { return a.value_ == b.value_; }
  friend bool operator!=(const String &a, const String &b) { return !(a == b); }
private:
  std::string value_;
};
inline uint32_t testMillis = 0;
inline uint32_t millis() { return testMillis; }
inline void delay(uint32_t ms) { testMillis += ms; }
inline struct {
  template<typename... Args> void printf(const char *, Args...) {}
  template<typename T> void print(const T &) {}
  template<typename T> void println(const T &) {}
  void println() {}
} Serial;
inline struct { int getFreeHeap() { return 0; } } rp2040;

#ifdef _WIN32
inline tm *gmtime_r(const time_t *time, tm *result) {
  return gmtime_s(result, time) == 0 ? result : nullptr;
}
#endif
