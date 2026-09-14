/* Copyright (C) 2026 Arthur Antunes; SPDX-License-Identifier: GPL-3.0-or-later */
#include "services/dashboard_data_service.h"
#include "views/dashboard_presenter.h"
#include "app/refresh_policy.h"
#include "api/dashboard_api_client.h"
#include <cstdio>
#include <cstring>

namespace {
int failures = 0;
void check(bool condition, const char *name) {
  if (!condition) { std::fprintf(stderr, "FAIL: %s\n", name); ++failures; }
}
const char *weather = R"({"current":{"dt":1788793200,"temp":300,"weather":[{"id":800,"icon":"01d"}]},"daily":[{"dt":1788793200},{"dt":1788879600,"temp":{"min":290,"max":305}}]})";
const char *quote = R"({"text":"New quote","author":"Author"})";
const char *calendar = R"({"items":[{"summary":"New event","start":{"date":"2026-09-08"}}]})";
std::string commute(const char *duration) {
  return std::string(R"({"status":"OK","rows":[{"elements":[{"status":"OK","duration":{"text":")") +
      duration + R"(","value":600}}]}]})";
}
void queue(int status, const std::string &body, int attempts = 1) {
  for (int i = 0; i < attempts; ++i) httpResponses.push_back({status, body});
}
void fullSuccess(bool includeQuote = false, bool includeCalendar = true) {
  queue(200, weather);
  if (includeQuote) queue(200, quote);
  if (includeCalendar) queue(200, calendar);
  queue(200, commute("10 mins")); queue(200, commute("20 mins"));
}
WiFiClient input(const std::string &body) { WiFiClient client; client.body = body; return client; }
}

int main()
{
  WiFiClientSecure client;
  ClockService clock;
  clock.now.tm_year = 126; clock.now.tm_mon = 8; clock.now.tm_mday = 7; clock.now.tm_hour = 10;
  SensorManager sensor;
  sensor.next.ambientTemperature = 23;
  DashboardDataService service(client, clock, sensor);
  DashboardState state;
  DashboardPresenter presenter;
  fullSuccess(true);
  auto result = service.refresh(state, 100, true);
  check(result.attempted && result.attemptedAtMs == 100 && result.essentialDataSucceeded(), "successful attempt recorded");
  check(httpRequests.size() == 5 && httpResponses.empty(), "full refresh requests every API");
  check(result.calendarRequested && result.calendarStatus == 200, "calendar request recorded with a valid clock");
  check(state.quote.text == "New quote" && state.calendar.events.size() == 1 &&
        state.commuteToDestination2.rows[0].elements[0].duration.text == "20 mins", "independent sources loaded");
  check(state.hasIndoorReadings && sensor.reads == 1 && state.indoor.ambientTemperature == 23, "sensor loaded");
  check(state.lastSuccessfulUpdateTime.tm_hour == 10, "successful weather advances timestamp");
  auto view = presenter.present(state, result);
  check(view.connected && std::strcmp(view.updatedAt, "10:00:00") == 0, "presenter shows successful time and Wi-Fi");

  // A retry fetches hourly sources while retaining the daily quote.
  clock.now.tm_hour = 11;
  queue(503, "", 3); queue(200, R"({"items":[]})");
  queue(200, commute("11 mins")); queue(200, commute("21 mins"));
  const size_t before = httpRequests.size();
  result = service.refresh(state, 300100, true);
  check(!result.essentialDataSucceeded() && result.wifiConnected, "weather failure is not Wi-Fi failure");
  check(httpRequests.size() - before == 6 && httpResponses.empty(), "failed weather does not skip other sources");
  check(state.weather.current.dt == 1788793200 && state.quote.text == "New quote", "weather failure and same-day retry preserve daily quote");
  check(!result.quoteRequested && state.lastSuccessfulQuoteTime.tm_hour == 10, "same-day retry skips quote");
  check(state.hasCalendarResponse && state.calendar.events.empty(), "valid empty calendar clears events");
  check(state.commuteToDestination1.rows.size() == 1 &&
        state.commuteToDestination1.rows[0].elements[0].duration.text == "11 mins", "commute replaces instead of appending");
  view = presenter.present(state, result);
  check(view.connected && std::strcmp(view.updatedAt, "10:00:00") == 0, "weather failure keeps time and normal Wi-Fi");

  // Optional errors retain each cache, but a successful weather refresh ends retries.
  sensor.status = 1;
  sensor.next.ambientTemperature = 99;
  queue(200, weather); queue(500, "", 3);
  queue(200, R"({"status":"REQUEST_DENIED"})", 3); queue(500, "", 3);
  result = service.refresh(state, 600100, true);
  check(result.essentialDataSucceeded() && state.lastSuccessfulUpdateTime.tm_hour == 11, "optional failures allow weather success");
  check(state.quote.text == "New quote" && state.indoor.ambientTemperature == 23 &&
        state.commuteToDestination1.rows[0].elements[0].duration.text == "11 mins", "optional errors preserve cache");
  RefreshPolicy policy;
  policy.recordAttempt(600100);
  check(!policy.shouldRefresh(state.lastSuccessfulUpdateTime, state.currentTime, true,
                             result.essentialDataSucceeded(), 900100), "optional failures do not schedule retry");

  // Offline attempts are recorded and still read local sensors.
  WiFi.connection = WL_DISCONNECTED;
  sensor.status = 0;
  sensor.next.ambientTemperature = 24;
  const auto offlineRequests = httpRequests.size();
  const auto offlineReads = sensor.reads;
  result = service.refresh(state, 900100, false);
  check(result.attempted && !result.networkDataRequested && !result.wifiConnected &&
        result.attemptedAtMs == 900100, "failed Wi-Fi attempt recorded");
  check(httpRequests.size() == offlineRequests && sensor.reads == offlineReads + 1 &&
        state.indoor.ambientTemperature == 24, "offline attempt reads sensor without HTTP");
  WiFi.connection = WL_CONNECTED;
  check(!presenter.present(state, result).connected, "reconnection alone does not change recorded icon");

  // Wi-Fi loss after weather succeeds must keep the previous success time.
  clock.now.tm_hour = 12;
  queue(200, weather);
  httpResponses.push_back({200, calendar, true});
  result = service.refresh(state, 1200100, true);
  check(result.weatherStatus == 200 && !result.wifiConnected && !result.essentialDataSucceeded(), "mid-refresh Wi-Fi loss is retained");
  check(state.lastSuccessfulUpdateTime.tm_hour == 11 && httpResponses.empty(), "Wi-Fi loss retains timestamp");
  WiFi.connection = WL_CONNECTED;
  check(!presenter.present(state, result).connected, "post-failure reconnection waits for next refresh");

  clock.valid = false;
  const auto beforeUnsyncedRequests = httpRequests.size();
  fullSuccess(false, false);
  result = service.refresh(state, 1500100, true);
  check(!result.essentialDataSucceeded() && result.wifiConnected && state.lastSuccessfulUpdateTime.tm_hour == 11,
        "clock failure preserves timestamp and triggers retry");
  check(!result.calendarRequested && result.calendarStatus == 0 &&
        httpRequests.size() - beforeUnsyncedRequests == 3 && httpResponses.empty(),
        "clock failure skips calendar while weather and commutes still run");
  check(state.hasCalendarResponse && state.calendar.events.size() == 1 &&
        state.calendar.events[0].summary == "New event", "unsynced clock preserves cached calendar");
  clock.valid = true;
  fullSuccess();
  result = service.refresh(state, 1800100, true);
  check(result.essentialDataSucceeded() && presenter.present(state, result).connected &&
        state.lastSuccessfulUpdateTime.tm_hour == 12, "full retry recovers connectivity and timestamp");

  // Parser regressions: malformed/API-error responses cannot destroy good values.
  for (const char *body : {"{", "{}", R"({"current":{"dt":1}})"}) {
    auto stream = input(body);
    check(bool(deserializeOneCall(stream, state.weather)) && state.weather.current.dt == 1788793200,
          "invalid weather retains cached response");
  }
  auto shortWeather = input(R"({"current":{"dt":1788793300,"temp":301},"daily":[]})");
  check(!deserializeOneCall(shortWeather, state.weather) && state.weather.daily[1].dt == 0,
        "shorter forecast clears obsolete days");
  for (const char *body : {"{", "{}", R"({"status":"REQUEST_DENIED"})",
       R"({"status":"OK","rows":[{"elements":[{"status":"ZERO_RESULTS"}]}]})",
       R"({"status":"OK","rows":[{"elements":[{"status":"OK"}]}]})"}) {
    auto stream = input(body);
    check(bool(deserializeGoogleMapsResponse(stream, state.commuteToDestination1)) &&
          state.commuteToDestination1.rows[0].elements[0].duration.text == "10 mins", "invalid commute retains cache");
  }
  for (int i = 0; i < 20; ++i) {
    auto stream = input(commute("Updated commute"));
    check(!deserializeGoogleMapsResponse(stream, state.commuteToDestination1) &&
          state.commuteToDestination1.rows.size() == 1 &&
          state.commuteToDestination1.rows[0].elements[0].duration.text == "Updated commute", "repeated commute updates replace cache");
  }
  for (const char *body : {"{", "{}", R"({"items":[{}]})"}) {
    auto stream = input(body);
    check(bool(deserializeGoogleCalendarResponse(stream, state.calendar)) && state.calendar.events.size() == 1,
          "invalid calendar preserves events");
  }
  queue(200, R"({"text":""})", 3);
  check(getStoicQuote(client, state.quote) != 200 && state.quote.text == "New quote", "invalid quote retains cache");

  // Quote dates are independent of weather success and include month and year.
  ++clock.now.tm_mday;
  queue(200, weather); queue(503, "", 3); queue(200, calendar);
  queue(200, commute("10 mins")); queue(200, commute("20 mins"));
  result = service.refresh(state, 2100100, true);
  check(result.quoteRequested && result.quoteStatus == 503 && result.essentialDataSucceeded(),
        "new-day quote failure does not turn weather success into failure");
  check(state.quote.text == "New quote" && state.lastSuccessfulQuoteTime.tm_mday == 7,
        "failed daily quote preserves cached text and its date");
  policy.recordAttempt(2100100);
  check(!policy.shouldRefresh(state.lastSuccessfulUpdateTime, state.currentTime, true,
                             result.essentialDataSucceeded(), 2400100), "quote failure alone waits until next hour");
  queue(503, "", 3); queue(200, R"({"text":"Next day's quote"})"); queue(200, calendar);
  queue(200, commute("10 mins")); queue(200, commute("20 mins"));
  result = service.refresh(state, 5700100, true);
  check(result.quoteRequested && result.quoteStatus == 200 && !result.essentialDataSucceeded() &&
        state.quote.text == "Next day's quote" && state.lastSuccessfulQuoteTime.tm_mday == 8,
        "daily quote success is recorded even when weather fails");
  fullSuccess();
  result = service.refresh(state, 6000100, true);
  check(!result.quoteRequested && state.quote.text == "Next day's quote", "weather retry keeps new daily quote");
  ++clock.now.tm_mon;
  fullSuccess(true);
  result = service.refresh(state, 6300100, true);
  check(result.quoteRequested && state.lastSuccessfulQuoteTime.tm_mon == clock.now.tm_mon,
        "same day number in another month fetches quote");
  ++clock.now.tm_year;
  fullSuccess(true);
  result = service.refresh(state, 6600100, true);
  check(result.quoteRequested && state.lastSuccessfulQuoteTime.tm_year == clock.now.tm_year,
        "same date in another year fetches quote");

  // A startup quote without a clock must not change on each recovery attempt.
  DashboardState unsynced;
  clock.valid = false;
  fullSuccess(true, false);
  result = service.refresh(unsynced, 6900100, true);
  check(result.quoteRequested && unsynced.quote.text == "New quote" &&
        unsynced.lastSuccessfulQuoteTime.tm_year == 0, "missing quote loads before clock sync");
  check(!result.calendarRequested && !unsynced.hasCalendarResponse && unsynced.calendar.events.empty(),
        "unsynced startup leaves calendar unavailable");
  fullSuccess(false, false);
  result = service.refresh(unsynced, 7200100, true);
  check(!result.quoteRequested, "unknown clock retains existing quote on retries");
  clock.valid = true;
  fullSuccess();
  result = service.refresh(unsynced, 7500100, true);
  check(!result.quoteRequested && unsynced.lastSuccessfulQuoteTime.tm_year == clock.now.tm_year,
        "first clock sync dates existing quote without replacing it");
  check(result.calendarRequested && result.calendarStatus == 200 && unsynced.hasCalendarResponse,
        "first clock sync enables calendar requests");
  unsynced.quote.text = "";
  fullSuccess(true);
  result = service.refresh(unsynced, 7800100, true);
  check(result.quoteRequested && unsynced.quote.text == "New quote", "missing quote fetches even on same day");
  check(httpResponses.empty(), "all expected requests consumed");
  return failures ? 1 : 0;
}
