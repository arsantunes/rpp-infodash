#pragma once
#include "Arduino.h"
#ifdef PICO_CYW43_SUPPORTED
#include <lwip/dhcp.h>
constexpr int WIFI_STA = 1;
#endif
enum wl_status_t { WL_CONNECTED = 3, WL_CONNECT_FAILED = 4, WL_DISCONNECTED = 6 };
inline struct TestWiFi {
  wl_status_t connection = WL_CONNECTED;
  wl_status_t status() const { return connection; }
#ifdef PICO_CYW43_SUPPORTED
  bool accessPoint = false;
  bool started = false;
  unsigned joins = 0;
  void mode(int) {}
  int RSSI() const { return -60; }
  struct IP { String toString() const { return "192.0.2.1"; } };
  IP localIP() const { return {}; }
  void begin(const char *, const char *) {
    ++joins;
    if (station.registered || station.dhcp) throw std::runtime_error("stale interface on retry");
    CYW43::_netif = &station;
    station.registered = true;
    started = station.dhcp = accessPoint;
    connection = started ? WL_CONNECTED : WL_CONNECT_FAILED;
  }
  void disconnect() {
    // Arduino-Pico 4.3 skips netif_remove when the radio failed to join.
    if (started) {
      netif_remove(&station);
      CYW43::_netif = nullptr;
      started = false;
    }
    connection = WL_DISCONNECTED;
  }
#endif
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
