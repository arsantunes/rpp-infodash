/* Copyright (C) 2026 Arthur Antunes; SPDX-License-Identifier: GPL-3.0-or-later */
#include "services/clock_service.h"
#include "api/dashboard_api_client.h"
#include "config.h"
#include <cstdio>
#include <cstring>

namespace {
int failures = 0;
void check(bool condition, const char *name) {
  if (!condition) { std::fprintf(stderr, "FAIL: %s\n", name); ++failures; }
}

void checkOffset(int64_t offset, time_t epoch, const char *expectedLocal, const char *expectedUtc) {
  UTC_IN_SECONDS = offset;
  ntpEpoch = epoch;
  ntpTimeSet = false;
  ntpUpdateSucceeded = true;
  ClockService clock;
  tm local{};
  check(clock.update(local, true), "synchronized clock supplies local time");
  char formatted[25];
  strftime(formatted, sizeof(formatted), "%Y-%m-%dT%H:%M:%S", &local);
  check(std::strcmp(formatted, expectedLocal) == 0, "local fields apply offset across date boundaries");
  check(clock.utcEpochTime() == epoch, "epoch remains UTC for every configured offset");

  WiFiClientSecure client;
  gcal_resp_t calendar;
  httpRequests.clear();
  httpResponses.push_back({200, R"({"items":[]})"});
  check(getNextEvents(client, calendar, clock.utcEpochTime()) == 200, "calendar accepts clock timestamp");
  check(httpRequests.size() == 1 &&
        httpRequests[0].find(std::string("&timeMin=") + expectedUtc + "Z") != std::string::npos,
        "calendar cutoff uses UTC even when local date differs");
}

void unsynchronizedClockPreservesLocalTime() {
  UTC_IN_SECONDS = -6 * 3600;
  ntpEpoch = 120;
  ntpTimeSet = false;
  ntpUpdateSucceeded = false;
  ClockService clock;
  tm local{};
  ntpUpdates = ntpStops = 0;
  check(!clock.update(local, false) && local.tm_year == 0, "offline startup clock stays invalid");
  for (int i = 0; i < 7200; ++i) clock.readLocalTime(local);
  check(ntpUpdates == 0, "two hours of offline ticks never touch the network");
  check(!clock.update(local, true) && ntpUpdates == 1 && ntpStops == 1,
        "unsuccessful sync closes UDP until the next refresh");

  ntpEpoch = 1788793200;
  ntpUpdateSucceeded = true;
  check(clock.update(local, true) && local.tm_year == 126 && local.tm_hour == 9, "NTP sync recovers local clock");
  check(ntpUpdates == 2 && ntpStops == 2, "success also releases the UDP socket");
  ntpTimeSet = false;
  ntpUpdateSucceeded = false;
  check(!clock.update(local, true) && local.tm_year == 126 && local.tm_hour == 9,
        "unavailable clock preserves previous local fields");

  // NTPClient can return false between updates or on a later network failure.
  ntpTimeSet = true;
  ntpEpoch += 3600;
  check(clock.update(local, false) && local.tm_hour == 10 && ntpUpdates == 3,
        "previously synchronized time remains usable without a fresh NTP response");
}
}

int main() {
  checkOffset(0, 1788793200, "2026-09-07T15:00:00", "2026-09-07T15:00:00");
  checkOffset(-6 * 3600, 1788793200, "2026-09-07T09:00:00", "2026-09-07T15:00:00");
  checkOffset(5 * 3600 + 1800, 1788793200, "2026-09-07T20:30:00", "2026-09-07T15:00:00");
  checkOffset(-6 * 3600, 1767234600, "2025-12-31T20:30:00", "2026-01-01T02:30:00");
  checkOffset(5 * 3600 + 1800, 1798757100, "2027-01-01T04:15:00", "2026-12-31T22:45:00");
  unsynchronizedClockPreservesLocalTime();
  return failures ? 1 : 0;
}
