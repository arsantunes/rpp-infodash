#pragma once
#include "Arduino.h"
enum wl_status_t { WL_CONNECTED = 3, WL_CONNECT_FAILED = 4, WL_DISCONNECTED = 6 };
inline struct {
  wl_status_t connection = WL_CONNECTED;
  wl_status_t status() const { return connection; }
} WiFi;
class WiFiClient {
public:
  std::string body;
  size_t position = 0;
  int read() { return position < body.size() ? static_cast<unsigned char>(body[position++]) : -1; }
  size_t readBytes(char *buffer, size_t length) {
    const size_t count = (std::min)(length, body.size() - position);
    std::memcpy(buffer, body.data() + position, count);
    position += count;
    return count;
  }
  String readStringUntil(char delimiter) {
    std::string result;
    int ch;
    while ((ch = read()) != -1 && ch != delimiter) result += static_cast<char>(ch);
    return result;
  }
  void stop() {}
};
