/* Copyright (C) 2026 Arthur Antunes; SPDX-License-Identifier: GPL-3.0-or-later */
#include "hardware/sensor_manager.h"
#include <cstdio>
#include <limits>

namespace {
int failures = 0;
void check(bool condition, const char *name) {
  if (!condition) { std::fprintf(stderr, "FAIL: %s\n", name); ++failures; }
}
struct Fixture {
  SensorManager sensor;
  SensorData data{};
  Fixture() {
    testSensor = {};
    testMillis = 0;
    data.ambientTemperature = 23;
    data.massConcentrationPm2p5 = 10;
    data.vocIndexDescription = "Cached VOC";
    data.pmDescription = "Cached PM";
  }
  void checkCache() {
    check(data.ambientTemperature == 23 && data.massConcentrationPm2p5 == 10 &&
          data.vocIndexDescription == "Cached VOC" && data.pmDescription == "Cached PM",
          "readiness failure preserves readings and descriptions");
  }
};

void readinessTimeout() {
  for (uint32_t startedAt : {0u, std::numeric_limits<uint32_t>::max() - 2500u}) {
    Fixture f;
    testMillis = startedAt;
    testSensor.readyAfterPolls = 51;
    check(f.sensor.readMeasuredValues(f.data) == SensorStatus::readinessTimeout,
          "unready sensor returns named timeout");
    check(testMillis - startedAt == 5000 && testSensor.polls == 50 && testSensor.reads == 0,
          "five-second timeout skips measurement read, including millis wraparound");
    f.checkCache();
  }
}

void readinessError() {
  Fixture f;
  testSensor.readyError = 42;
  check(f.sensor.readMeasuredValues(f.data) == 42 && testSensor.reads == 0,
        "readiness error propagates without reading measurements");
  f.checkCache();
}

void readyBeforeDeadline() {
  Fixture f;
  testSensor.readyAfterPolls = 50;
  testSensor.next.ambientTemperature = 24;
  check(f.sensor.readMeasuredValues(f.data) == 0 && testSensor.reads == 1 &&
        f.data.ambientTemperature == 24, "last poll before timeout still accepts ready data");
}

void measurementError() {
  Fixture f;
  testSensor.readError = 43;
  check(f.sensor.readMeasuredValues(f.data) == 43 && testSensor.reads == 1,
        "measurement errors propagate to the cache-owning data service");
}

void classificationsStayUnchanged() {
  struct Case { float voc, pm; const char *vocLabel, *pmLabel; };
  for (const Case &c : {Case{149, 54, "Clean", "Good"}, Case{150, 55, "Good", "Poor"},
                        Case{299, 154, "Good", "Poor"}, Case{300, 155, "High", "Bad"}}) {
    Fixture f;
    testSensor.next.vocIndex = c.voc;
    testSensor.next.massConcentrationPm2p5 = c.pm;
    testSensor.next.massConcentrationPm10p0 = 999;
    check(f.sensor.readMeasuredValues(f.data) == 0 &&
          f.data.vocIndexDescription == c.vocLabel && f.data.pmDescription == c.pmLabel,
          "VOC and PM2.5 classification boundaries stay unchanged");
  }
}
}

int main() {
  readinessTimeout();
  readinessError();
  readyBeforeDeadline();
  measurementError();
  classificationsStayUnchanged();
  return failures ? 1 : 0;
}
