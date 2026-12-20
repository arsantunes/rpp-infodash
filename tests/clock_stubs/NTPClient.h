#pragma once
#include <Arduino.h>
#include <WiFiUdp.h>

inline bool ntpTimeSet = false;
inline bool ntpUpdateSucceeded = false;
inline time_t ntpEpoch = 0;
inline unsigned ntpUpdates = 0;
inline unsigned ntpStops = 0;

class NTPClient {
public:
  NTPClient(WiFiUDP &, const char *, long offset, unsigned long) : offset_(offset) {}
  void end() { ++ntpStops; }
  bool update() {
    ++ntpUpdates;
    if (ntpUpdateSucceeded) ntpTimeSet = true;
    return ntpUpdateSucceeded;
  }
  bool isTimeSet() const { return ntpTimeSet; }
  time_t getEpochTime() const { return ntpEpoch + offset_; }
  String getFormattedTime() const { return "00:00:00"; }
private:
  long offset_;
};
