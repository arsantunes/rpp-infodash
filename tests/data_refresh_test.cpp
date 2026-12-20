/* Copyright (C) 2026 Arthur Antunes; SPDX-License-Identifier: GPL-3.0-or-later */
#include "services/dashboard_data_service.h"
#include "views/dashboard_presenter.h"
#include "app/refresh_policy.h"
#include "api/dashboard_api_client.h"
#include "hardware/sensor_status.h"
#include <cstdio>
#include <cstring>

namespace {
int failures = 0;
void check(bool condition, const char *name) {
  if (!condition) { std::fprintf(stderr, "FAIL: %s\n", name); ++failures; }
}
const char *weather = R"({"current":{"dt":1788793200,"temp":300,"weather":[{"id":800,"icon":"01d"}]},"daily":[{"dt":1788793200},{"dt":1788879600,"temp":{"min":290,"max":305}}]})";
const char *quote = R"({"data":{"author":"Author","quote":"New quote"}})";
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

struct Fixture {
  WiFiClientSecure client;
  ClockService clock;
  SensorManager sensor;
  DashboardDataService service{client, clock, sensor};
  DashboardState state;
  DashboardPresenter presenter;

  Fixture() {
    httpResponses.clear();
    httpRequests.clear();
    httpAttempts.clear();
    httpBeginResults.clear();
    WiFi.connection = WL_CONNECTED;
    testMillis = 0;
    clock.now.tm_year = 126; clock.now.tm_mon = 8;
    clock.now.tm_mday = 7; clock.now.tm_hour = 10;
    sensor.next.ambientTemperature = 23;
  }

  ~Fixture() { check(httpResponses.empty(), "scenario consumed all expected responses"); }

  void seedCache() {
    fullSuccess(true);
    check(service.refresh(state, 100, true).essentialDataSucceeded(), "fixture loads initial cache");
    httpRequests.clear();
    httpAttempts.clear();
  }
};

void successfulRefresh()
{
  Fixture f;
  fullSuccess(true);
  auto result = f.service.refresh(f.state, 100, true);
  check(result.attempted && result.attemptedAtMs == 100 && result.essentialDataSucceeded(), "successful attempt recorded");
  check(httpRequests.size() == 5 && httpResponses.empty(), "full refresh requests every API");
  check(result.calendarRequested && result.calendarStatus == 200, "calendar request recorded with a valid clock");
  check(f.state.quote.text == "New quote" && f.state.calendar.events.size() == 1 &&
        f.state.commuteToDestination2.rows[0].elements[0].duration.text == "20 mins", "independent sources loaded");
  check(f.state.hasIndoorReadings && f.sensor.reads == 1 && f.state.indoor.ambientTemperature == 23, "sensor loaded");
  check(f.state.lastSuccessfulUpdateTime.tm_hour == 10, "successful weather advances timestamp");
  auto view = f.presenter.present(f.state, result);
  check(view.connected && std::strcmp(view.updatedAt, "10:00:00") == 0, "presenter shows successful time and Wi-Fi");
}

void weatherFailureKeepsCache()
{
  Fixture f;
  f.seedCache();
  // A retry fetches hourly sources while retaining the daily quote.
  f.clock.now.tm_hour = 11;
  queue(503, "", 3); queue(200, R"({"items":[]})");
  queue(200, commute("11 mins")); queue(200, commute("21 mins"));
  const size_t before = httpRequests.size();
  auto result = f.service.refresh(f.state, 300100, true);
  check(!result.essentialDataSucceeded() && result.wifiConnected, "weather failure is not Wi-Fi failure");
  check(httpRequests.size() - before == 6 && httpResponses.empty(), "failed weather does not skip other sources");
  check(f.state.weather.current.dt == 1788793200 && f.state.quote.text == "New quote", "weather failure and same-day retry preserve daily quote");
  check(!result.quoteRequested && f.state.lastSuccessfulQuoteTime.tm_hour == 10, "same-day retry skips quote");
  check(f.state.hasCalendarResponse && f.state.calendar.events.empty(), "valid empty calendar clears events");
  check(f.state.commuteToDestination1.rows.size() == 1 &&
        f.state.commuteToDestination1.rows[0].elements[0].duration.text == "11 mins", "commute replaces instead of appending");
  auto view = f.presenter.present(f.state, result);
  check(view.connected && std::strcmp(view.updatedAt, "10:00:00") == 0, "weather failure keeps time and normal Wi-Fi");
}

void optionalFailuresKeepCache()
{
  Fixture f;
  f.seedCache();
  // Optional errors retain each cache, but a successful weather refresh ends retries.
  f.clock.now.tm_hour = 11;
  f.sensor.status = SensorStatus::readinessTimeout;
  f.sensor.next.ambientTemperature = 99;
  queue(200, weather); queue(500, "", 3);
  queue(200, R"({"status":"REQUEST_DENIED"})", 3); queue(500, "", 3);
  auto result = f.service.refresh(f.state, 600100, true);
  check(result.essentialDataSucceeded() && f.state.lastSuccessfulUpdateTime.tm_hour == 11, "optional failures allow weather success");
  check(f.state.quote.text == "New quote" && f.state.indoor.ambientTemperature == 23 &&
        f.state.commuteToDestination1.rows[0].elements[0].duration.text == "10 mins", "optional errors preserve cache");
  RefreshPolicy policy;
  policy.recordAttempt(600100);
  check(!policy.shouldRefresh(f.state.lastSuccessfulUpdateTime, f.state.currentTime, true,
                             result.essentialDataSucceeded(), 900100), "optional failures do not schedule retry");

  check(result.sensorStatus == SensorStatus::readinessTimeout && f.state.hasIndoorReadings,
        "sensor timeout is reported while cached readings stay available");
  check(f.state.hasCalendarResponse && f.state.calendar.events[0].summary == "New event" &&
        f.state.commuteToDestination2.rows[0].elements[0].duration.text == "20 mins",
        "failed calendar and second commute preserve their caches");
}

void offlineRefreshReadsSensor()
{
  Fixture f;
  f.seedCache();
  // Offline attempts are recorded and still read local sensors.
  WiFi.connection = WL_DISCONNECTED;
  f.sensor.status = 0;
  f.sensor.next.ambientTemperature = 24;
  const auto offlineRequests = httpRequests.size();
  const auto offlineReads = f.sensor.reads;
  auto result = f.service.refresh(f.state, 900100, false);
  check(result.attempted && !result.networkDataRequested && !result.wifiConnected &&
        result.attemptedAtMs == 900100, "failed Wi-Fi attempt recorded");
  check(httpRequests.size() == offlineRequests && f.sensor.reads == offlineReads + 1 &&
        f.state.indoor.ambientTemperature == 24, "offline attempt reads sensor without HTTP");
  WiFi.connection = WL_CONNECTED;
  check(!f.presenter.present(f.state, result).connected, "reconnection alone does not change recorded icon");
}

void wifiLossKeepsTimestamp()
{
  Fixture f;
  f.seedCache();
  // Wi-Fi loss after weather succeeds must keep the previous success time.
  f.clock.now.tm_hour = 12;
  queue(200, weather);
  httpResponses.push_back({200, calendar, true});
  auto result = f.service.refresh(f.state, 1200100, true);
  check(result.weatherStatus == 200 && !result.wifiConnected && !result.essentialDataSucceeded(), "mid-refresh Wi-Fi loss is retained");
  check(f.state.lastSuccessfulUpdateTime.tm_hour == 10 && httpResponses.empty(), "Wi-Fi loss retains timestamp");
  WiFi.connection = WL_CONNECTED;
  check(!f.presenter.present(f.state, result).connected, "post-failure reconnection waits for next refresh");
}

void clockFailureSkipsCalendarAndRecovers()
{
  Fixture f;
  f.seedCache();
  f.clock.now.tm_hour = 12;
  f.clock.valid = false;
  const auto beforeUnsyncedRequests = httpRequests.size();
  fullSuccess(false, false);
  auto result = f.service.refresh(f.state, 1500100, true);
  check(!result.essentialDataSucceeded() && result.wifiConnected && f.state.lastSuccessfulUpdateTime.tm_hour == 10,
        "clock failure preserves timestamp and triggers retry");
  check(!result.calendarRequested && result.calendarStatus == 0 &&
        httpRequests.size() - beforeUnsyncedRequests == 3 && httpResponses.empty(),
        "clock failure skips calendar while weather and commutes still run");
  check(f.state.hasCalendarResponse && f.state.calendar.events.size() == 1 &&
        f.state.calendar.events[0].summary == "New event", "unsynced clock preserves cached calendar");
  f.clock.valid = true;
  fullSuccess();
  result = f.service.refresh(f.state, 1800100, true);
  check(result.essentialDataSucceeded() && f.presenter.present(f.state, result).connected &&
        f.state.lastSuccessfulUpdateTime.tm_hour == 12, "full retry recovers connectivity and timestamp");
}

void weatherParserPreservesCache()
{
  Fixture f;
  f.seedCache();
  // Parser regressions: malformed/API-error responses cannot destroy good values.
  for (const char *body : {"{", "{}", R"({"current":{"dt":1}})",
                           R"({"current":{"dt":1,"temp":1e80}})"}) {
    auto stream = input(body);
    check(bool(deserializeOneCall(stream, f.state.weather)) && f.state.weather.current.dt == 1788793200,
          "invalid weather retains cached response");
  }
  auto shortWeather = input(R"({"current":{"dt":1788793300,"temp":301},"daily":[]})");
  check(!deserializeOneCall(shortWeather, f.state.weather) && f.state.weather.daily[1].dt == 0,
        "shorter forecast clears obsolete days");
}

void commuteParserReplacesCache()
{
  Fixture f;
  f.seedCache();
  for (const char *body : {"{", "{}", R"({"status":"REQUEST_DENIED"})",
       R"({"status":"OK","rows":[{"elements":[{"status":"ZERO_RESULTS"}]}]})",
       R"({"status":"OK","rows":[{"elements":[{"status":"OK"}]}]})"}) {
    auto stream = input(body);
    check(bool(deserializeGoogleMapsResponse(stream, f.state.commuteToDestination1)) &&
          f.state.commuteToDestination1.rows[0].elements[0].duration.text == "10 mins", "invalid commute retains cache");
  }
  for (int i = 0; i < 20; ++i) {
    auto stream = input(commute("Updated commute"));
    check(!deserializeGoogleMapsResponse(stream, f.state.commuteToDestination1) &&
          f.state.commuteToDestination1.rows.size() == 1 &&
          f.state.commuteToDestination1.rows[0].elements[0].duration.text == "Updated commute", "repeated commute updates replace cache");
  }
}

void calendarAndQuoteParsersPreserveCache()
{
  Fixture f;
  f.seedCache();
  for (const char *body : {"{", "{}", R"({"items":[{}]})"}) {
    auto stream = input(body);
    check(bool(deserializeGoogleCalendarResponse(stream, f.state.calendar)) && f.state.calendar.events.size() == 1,
          "invalid calendar preserves events");
  }
  queue(200, R"({"data":{"quote":""}})");
  queue(200, R"({"data":{"quote":"  \t\n"}})");
  queue(200, R"({"data":{"quote":null}})");
  check(getStoicQuote(f.client, f.state.quote) != 200 && f.state.quote.text == "New quote", "invalid quote retains cache");
}

void dailyQuoteRetriesIndependently()
{
  Fixture f;
  f.seedCache();
  // Quote dates are independent of weather success and include month and year.
  ++f.clock.now.tm_mday;
  queue(200, weather); queue(503, "", 3); queue(200, calendar);
  queue(200, commute("10 mins")); queue(200, commute("20 mins"));
  auto result = f.service.refresh(f.state, 2100100, true);
  check(result.quoteRequested && result.quoteStatus == 503 && result.essentialDataSucceeded(),
        "new-day quote failure does not turn weather success into failure");
  check(f.state.quote.text == "New quote" && f.state.lastSuccessfulQuoteTime.tm_mday == 7,
        "failed daily quote preserves cached text and its date");
  RefreshPolicy policy;
  policy.recordAttempt(2100100);
  check(!policy.shouldRefresh(f.state.lastSuccessfulUpdateTime, f.state.currentTime, true,
                             result.essentialDataSucceeded(), 2400100), "quote failure alone waits until next hour");
  queue(503, "", 3); queue(200, R"({"data":{"quote":"Next day's quote"}})"); queue(200, calendar);
  queue(200, commute("10 mins")); queue(200, commute("20 mins"));
  result = f.service.refresh(f.state, 5700100, true);
  check(result.quoteRequested && result.quoteStatus == 200 && !result.essentialDataSucceeded() &&
        f.state.quote.text == "Next day's quote" && f.state.quote.author == "" &&
        f.state.lastSuccessfulQuoteTime.tm_mday == 8,
        "daily quote success is recorded even when weather fails");
  fullSuccess();
  result = f.service.refresh(f.state, 6000100, true);
  check(!result.quoteRequested && f.state.quote.text == "Next day's quote", "weather retry keeps new daily quote");
}

void quoteDateIncludesMonthAndYear()
{
  Fixture f;
  f.seedCache();
  ++f.clock.now.tm_mon;
  fullSuccess(true);
  auto result = f.service.refresh(f.state, 6300100, true);
  check(result.quoteRequested && f.state.lastSuccessfulQuoteTime.tm_mon == f.clock.now.tm_mon,
        "same day number in another month fetches quote");
  ++f.clock.now.tm_year;
  fullSuccess(true);
  result = f.service.refresh(f.state, 6600100, true);
  check(result.quoteRequested && f.state.lastSuccessfulQuoteTime.tm_year == f.clock.now.tm_year,
        "same date in another year fetches quote");
}

void startupQuoteSurvivesClockSync()
{
  Fixture f;
  // A startup quote without a clock must not change on each recovery attempt.
  f.clock.valid = false;
  fullSuccess(true, false);
  auto result = f.service.refresh(f.state, 6900100, true);
  check(result.quoteRequested && f.state.quote.text == "New quote" &&
        f.state.lastSuccessfulQuoteTime.tm_year == 0, "missing quote loads before clock sync");
  check(!result.calendarRequested && !f.state.hasCalendarResponse && f.state.calendar.events.empty(),
        "unsynced startup leaves calendar unavailable");
  fullSuccess(false, false);
  result = f.service.refresh(f.state, 7200100, true);
  check(!result.quoteRequested, "unknown clock retains existing quote on retries");
  f.clock.valid = true;
  fullSuccess();
  result = f.service.refresh(f.state, 7500100, true);
  check(!result.quoteRequested && f.state.lastSuccessfulQuoteTime.tm_year == f.clock.now.tm_year,
        "first clock sync dates existing quote without replacing it");
  check(result.calendarRequested && result.calendarStatus == 200 && f.state.hasCalendarResponse,
        "first clock sync enables calendar requests");
  f.state.quote.text = "";
  fullSuccess(true);
  result = f.service.refresh(f.state, 7800100, true);
  check(result.quoteRequested && f.state.quote.text == "New quote", "missing quote fetches even on same day");
  check(httpResponses.empty(), "all expected requests consumed");
}

void sensorTimeoutBeforeFirstReading()
{
  Fixture f;
  f.sensor.status = SensorStatus::readinessTimeout;
  WiFi.connection = WL_DISCONNECTED;
  auto result = f.service.refresh(f.state, 100, false);
  check(result.sensorStatus == SensorStatus::readinessTimeout && !f.state.hasIndoorReadings,
        "startup sensor timeout leaves readings unavailable");
}
} // namespace

int main()
{
  successfulRefresh();
  weatherFailureKeepsCache();
  optionalFailuresKeepCache();
  offlineRefreshReadsSensor();
  wifiLossKeepsTimestamp();
  clockFailureSkipsCalendarAndRecovers();
  weatherParserPreservesCache();
  commuteParserReplacesCache();
  calendarAndQuoteParsersPreserveCache();
  dailyQuoteRetriesIndependently();
  quoteDateIncludesMonthAndYear();
  startupQuoteSurvivesClockSync();
  sensorTimeoutBeforeFirstReading();
  return failures ? 1 : 0;
}
