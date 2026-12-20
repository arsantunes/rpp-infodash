/* Copyright (C) 2026 Arthur Antunes; SPDX-License-Identifier: GPL-3.0-or-later */
#include "app/dashboard_app.h"
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>

namespace {
int failures = 0;
unsigned renders = 0;
DashboardViewData view;

void check(bool ok, const char *name) {
  if (!ok) { std::fprintf(stderr, "FAIL: %s\n", name); ++failures; }
}

void queue(int status, const char *body, int count = 1) {
  while (count-- > 0) httpResponses.push_back({status, body});
}

void hourlyData(bool quoteFails = false) {
  queue(200, R"({"current":{"dt":1788793200,"temp":300}})");
  if (quoteFails) queue(503, "", 3);
  queue(200, R"({"items":[]})");
  queue(200, R"({"status":"OK","rows":[{"elements":[{"status":"OK","duration":{"text":"10 mins","value":600}}]}]})", 2);
}
}

void SerialConsole::begin() {}
void SerialConsole::info(const char *, const char *) {}
void SerialConsole::tick(const DashboardState &, const DashboardRefreshResult &, const NetworkManager &) {}
void initDashboardView() {}
void initDisplay() {}
void updateDashboardView(const DashboardViewData &data) { view = data; }
void refreshDisplay() { ++renders; }

int main() {
  DashboardApp app;
  WiFi.connection = WL_DISCONNECTED;
  testSensor.readyError = 42;
  const uint32_t start = std::numeric_limits<uint32_t>::max() - 15000;
  testMillis = start;
  app.init();
  check(testMillis - start == 30000 && !view.connected && !view.weatherAvailable,
        "failed join times out across millis rollover and still displays offline data");

  auto tickAt = [&](unsigned minutes) {
    testMillis = start + minutes * 60000u - 1000;
    app.tick();
  };
  tickAt(4);
  check(WiFi.joins == 1, "no early reconnect");
  for (unsigned minute = 5; minute < 180; minute += 5) tickAt(minute);
  check(WiFi.joins == 36 && !station.registered && httpRequests.empty() && ntpUpdates == 0,
        "three hours offline leave no stale interface or network requests");

  WiFi.accessPoint = true;
  ntpEpoch = 1788793200;
  ntpUpdateSucceeded = true;
  testSensor.readyError = 0;
  testSensor.next.ambientTemperature = std::numeric_limits<float>::quiet_NaN();
  hourlyData(true);
  tickAt(180);
  check(view.connected && view.weatherAvailable && std::isfinite(view.currentTemperatureF) &&
        !std::isfinite(view.indoorTemperatureF) && !view.quote[0],
        "Wi-Fi, NTP and weather recover with a missing quote and sensor temperature");
  const auto requests = httpRequests.size();
  const auto displays = renders;
  queue(503, "", 3);
  tickAt(185);
  check(renders == displays && httpRequests.size() == requests + 3,
        "missing data retries leave unchanged panel alone");
  testSensor.next.ambientTemperature = 20;
  queue(200, R"({"data":{"author":"Author","quote":"Recovered quote"}})");
  tickAt(190);
  check(std::string(view.quote) == "Recovered quote" && view.indoorTemperatureF == 68 &&
        renders == displays + 1 && httpRequests.size() == requests + 4 && ntpUpdates == 1,
        "only missing values are refreshed, with one redraw and no hourly requests");
  tickAt(195);
  check(renders == displays + 1 && testSensor.reads == 3, "missing data retries stop after success");

  ntpEpoch += 3600;
  testSensor.next.ambientTemperature = std::numeric_limits<float>::quiet_NaN();
  queue(-11, "", 12);
  tickAt(240);
  check(WiFi.joins == 37 && view.indoorTemperatureF == 68 && view.weatherAvailable &&
        std::string(view.quote) == "Recovered quote", "transport outage keeps all cached values");
  hourlyData();
  tickAt(245);
  check(WiFi.joins == 38 && view.connected && std::string(view.updatedAt) == "16:00:00",
        "unreachable servers force a fresh association on the next retry");

  ntpEpoch += 3600;
  WiFi.connection = WL_DISCONNECTED;
  WiFi.accessPoint = false;
  tickAt(300);
  check(!view.connected && view.weatherAvailable && std::string(view.quote) == "Recovered quote",
        "lost access point after a good refresh preserves cached data");
  WiFi.accessPoint = true;
  hourlyData();
  tickAt(305);
  check(view.connected && std::string(view.updatedAt) == "17:00:00",
        "rejoins and updates after an outage during normal operation");

  // Boot overnight with a working clock and weather but no quote.
  DashboardApp overnight;
  ntpEpoch += 6 * 3600;
  hourlyData(true);
  const uint32_t boot = testMillis;
  overnight.init();
  httpResponses.push_back({503, "", true});
  testMillis = boot + RefreshPolicy::retryIntervalMs;
  overnight.tick();
  check(!view.connected && !view.quote[0], "Wi-Fi loss during a quote-only retry reaches the display");
  queue(200, R"({"data":{"quote":"Overnight quote"}})");
  testMillis = boot + 2 * RefreshPolicy::retryIntervalMs;
  overnight.tick();
  check(view.connected && std::string(view.quote) == "Overnight quote" &&
        std::string(view.updatedAt) == "23:00:00", "overnight quote retry leaves the weather timestamp alone");
  check(httpResponses.empty(), "all expected requests made");
  return failures ? 1 : 0;
}
