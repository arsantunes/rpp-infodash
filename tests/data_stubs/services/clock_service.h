#pragma once
#include <ctime>
class ClockService {
public:
  bool valid = true;
  tm now{};
  bool update(tm &time, bool) { if (valid) time = now; return valid; }
  time_t utcEpochTime() const { return 1788793200; }
};
