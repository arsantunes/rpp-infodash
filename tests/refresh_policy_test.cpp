/* Copyright (C) 2026 Arthur Antunes; SPDX-License-Identifier: GPL-3.0-or-later */
#include "app/refresh_policy.h"
#include "models/dashboard_refresh_result.h"
#include <cstdio>
#include <limits>
#include <initializer_list>

int main()
{
  RefreshPolicy policy;
  tm last{}, current{};
  last.tm_year = current.tm_year = 126;
  last.tm_mday = current.tm_mday = 7;
  last.tm_hour = 9;
  current.tm_hour = 10;
  int failures = 0;
  auto check = [&](bool result, const char *name) {
    if (!result) { std::fprintf(stderr, "FAIL: %s\n", name); ++failures; }
  };
  const uint32_t interval = RefreshPolicy::retryIntervalMs;
  check(policy.shouldRefresh(last, current, true, true, 0), "new hour is due");
  policy.recordAttempt(0);
  check(!policy.shouldRefresh(last, current, true, false, interval - 1), "five minute minimum");
  check(policy.shouldRefresh(last, current, true, false, interval), "failed essential data retries");
  current.tm_hour = last.tm_hour;
  check(!policy.shouldRefresh(last, current, true, true, interval), "successful hour does not repeat");
  check(policy.shouldRefresh(last, current, true, false, interval), "failure retries within same hour");
  for (int hour : {0, 5, 23}) {
    current.tm_hour = hour;
    check(!policy.shouldRefresh(last, current, true, false, interval), "cached weather waits overnight");
    check(policy.shouldRefresh(last, current, false, false, interval), "missing weather recovers overnight");
  }
  for (int hour : {6, 22}) {
    current.tm_hour = hour;
    check(policy.shouldRefresh(last, current, true, true, interval), "daytime boundaries included");
  }
  current = last;
  ++current.tm_mon;
  check(policy.shouldRefresh(last, current, true, true, interval), "same day number next month refreshes");
  current = last;
  ++current.tm_year;
  check(policy.shouldRefresh(last, current, true, true, interval), "new year refreshes");
  current = {};
  check(policy.shouldRefresh(last, current, true, false, interval), "unknown clock recovers without knowing hour");
  const uint32_t nearWrap = std::numeric_limits<uint32_t>::max() - interval / 2;
  policy.recordAttempt(nearWrap);
  check(!policy.isRetryDue(nearWrap + interval - 1), "rollover respects minimum");
  check(policy.isRetryDue(nearWrap + interval), "rollover retry due");
  DashboardRefreshResult result;
  result.wifiConnected = result.timeUpdated = true;
  result.weatherStatus = 200;
  result.quoteStatus = result.calendarStatus = result.commuteToDestination1Status = 500;
  result.sensorStatus = 1;
  check(result.essentialDataSucceeded(), "optional failures do not trigger retries");
  result.wifiConnected = false;
  check(!result.essentialDataSucceeded(), "Wi-Fi loss triggers retry");
  result.wifiConnected = true;
  result.timeUpdated = false;
  check(!result.essentialDataSucceeded(), "clock failure triggers retry");
  result.timeUpdated = true;
  result.weatherStatus = 500;
  check(!result.essentialDataSucceeded(), "weather failure triggers retry");
  result.networkDataRequested = true;
  result.commuteToDestination1Status = result.commuteToDestination2Status = -11;
  check(!result.needsReconnect(), "server response keeps the connection");
  result.weatherStatus = -1;
  check(result.needsReconnect(), "transport failures across all requested hosts require rejoining");
  result.quoteRequested = true;
  result.quoteStatus = ApiStatus::jsonError(3);
  check(!result.needsReconnect(), "malformed data still proves the server was reachable");
  return failures ? 1 : 0;
}
