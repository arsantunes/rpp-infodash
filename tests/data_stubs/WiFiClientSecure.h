#pragma once
#include "WiFi.h"
class WiFiClientSecure : public WiFiClient {
public:
  int stopCalls = 0;
  void setInsecure() {}
  void stop() { ++stopCalls; }
};
