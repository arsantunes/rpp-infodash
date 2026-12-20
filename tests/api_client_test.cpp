/* Copyright (C) 2026 Arthur Antunes; SPDX-License-Identifier: GPL-3.0-or-later */
#include "api/dashboard_api_client.h"
#include "api/api_status.h"
#include <cstdio>

namespace
{
int failures = 0;
void check(bool condition, const char *name)
{
  if (!condition) { std::fprintf(stderr, "FAIL: %s\n", name); ++failures; }
}

struct Fixture
{
  WiFiClientSecure client;
  Fixture()
  {
    httpResponses.clear();
    httpRequests.clear();
    httpAttempts.clear();
    httpBeginResults.clear();
    WiFi.connection = WL_CONNECTED;
    testMillis = 0;
  }

  void checkAttempts(size_t expected)
  {
    check(httpAttempts.size() == expected, "expected number of HTTP attempts");
    check(client.stopCalls == static_cast<int>(expected), "client stopped after every attempt");
    for (size_t i = 0; i < httpAttempts.size(); ++i)
    {
      const auto &attempt = httpAttempts[i];
      check(attempt.http10, "HTTP/1.0 requested");
      check(attempt.timeoutMs == 5000, "five-second timeout retained");
      check(attempt.ended, "HTTP request cleaned up");
      check(attempt.clientStopsAtBegin == static_cast<int>(i), "previous connection closed before next attempt");
    }
  }
};

const char *quoteBody = R"({"data":{"author":"New author","quote":"New quote"}})";

void allEndpointsUseSharedTransport()
{
  Fixture fixture;
  owm_resp_onecall_t weather{};
  gmaps_resp_t commute;
  stoic_quote_t quote;
  gcal_resp_t calendar;
  httpResponses.push_back({200, R"({"current":{"dt":1788793200,"temp":300}})"});
  httpResponses.push_back({200, R"({"status":"OK","rows":[{"elements":[{"status":"OK","duration":{"text":"10 mins","value":600}}]}]})"});
  httpResponses.push_back({200, quoteBody});
  httpResponses.push_back({200, R"({"items":[{"summary":"Meeting","start":{"dateTime":"2026-09-08T09:05:00-06:00"}}]})"});
  check(getOWMonecall(fixture.client, weather) == 200, "weather endpoint succeeds");
  check(getGoogleMapsDistance(fixture.client, "home", "office", commute) == 200, "commute endpoint succeeds");
  check(getStoicQuote(fixture.client, quote) == 200, "quote endpoint succeeds");
  check(!httpRequests.empty() && httpRequests.back() == "https://stoic.tekloon.net/stoic-quote",
        "quote request uses the Tekloon endpoint");
  check(getNextEvents(fixture.client, calendar, 1788793200) == 200, "plain calendar JSON succeeds");
  check(calendar.events.size() == 1 && calendar.events[0].summary == "Meeting" &&
        calendar.events[0].startDateTime == "8 Sep @9:05", "timed event is parsed");
  check(quote.text == "New quote" && quote.author == "New author", "quote parser replaces data");
  fixture.checkAttempts(4);
  check(httpResponses.empty(), "all endpoint responses consumed");
  for (const auto &request : httpRequests)
    check(request.find("https://") == 0, "requests retain HTTPS");
}

void retriesRecoverAndCleanUp()
{
  Fixture fixture;
  stoic_quote_t quote;
  httpResponses.push_back({503, ""});
  httpResponses.push_back({200, "{"});
  httpResponses.push_back({200, quoteBody});
  check(getStoicQuote(fixture.client, quote) == 200 && quote.text == "New quote",
        "HTTP and JSON failures can recover");
  fixture.checkAttempts(3);
  if (httpAttempts.size() == 3)
    check(httpAttempts[0].startedAtMs == 0 && httpAttempts[1].startedAtMs == 1000 &&
          httpAttempts[2].startedAtMs == 3000, "one- and two-second backoff retained");
}

void failedAttemptsPreserveQuote()
{
  for (const int status : {503, -11, 200})
  {
    Fixture fixture;
    stoic_quote_t quote{"Cached quote", "Cached author"};
    for (int i = 0; i < 3; ++i) httpResponses.push_back({status, R"({"data":{"quote":""}})"});
    const int expected = status == 200
        ? ApiStatus::jsonError(DeserializationError::InvalidInput) : status;
    check(getStoicQuote(fixture.client, quote) == expected, "last failure returned after three attempts");
    check(quote.text == "Cached quote" && quote.author == "Cached author", "failed quote keeps cache");
    fixture.checkAttempts(3);
    check(testMillis == 3000 && httpResponses.empty(), "retry limit and backoff respected");
  }
}

void initializationFailureCleansUp()
{
  Fixture fixture;
  owm_resp_onecall_t weather{};
  weather.current.dt = 123;
  httpBeginResults.push_back(false);
  check(getOWMonecall(fixture.client, weather) == ApiStatus::initializationFailed,
        "weather initialization failure returned");
  check(weather.current.dt == 123 && httpRequests.empty(), "failed initialization skips GET and keeps cache");
  fixture.checkAttempts(1);
  check(testMillis == 0, "initialization failure returns immediately");
}

void avoidImmediateRetries()
{
  for (const int status : {301, 401, 403, 429})
  {
    Fixture fixture;
    stoic_quote_t quote{"Cached quote", "Author"};
    httpResponses.push_back({status, ""});
    check(getStoicQuote(fixture.client, quote) == status && quote.text == "Cached quote",
          "redirect and client errors keep the quote and defer new requests");
    fixture.checkAttempts(1);
  }
}

void wifiFailuresStopRequests()
{
  {
    Fixture fixture;
    WiFi.connection = WL_DISCONNECTED;
    stoic_quote_t quote{"Cached quote", "Author"};
    const int status = getStoicQuote(fixture.client, quote);
    check(status == ApiStatus::wifiError(WL_DISCONNECTED) && ApiStatus::isWifiError(status),
          "offline status uses Wi-Fi error range");
    check(httpRequests.empty() && quote.text == "Cached quote", "offline request retains cache");
    fixture.checkAttempts(0);
  }
  {
    Fixture fixture;
    stoic_quote_t quote{"Cached quote", "Author"};
    httpResponses.push_back({503, "", true});
    check(getStoicQuote(fixture.client, quote) == ApiStatus::wifiError(WL_DISCONNECTED),
          "Wi-Fi loss aborts retries");
    fixture.checkAttempts(1);
    check(httpRequests.size() == 1 && quote.text == "Cached quote", "no GET after Wi-Fi loss");
  }
  check(!ApiStatus::isWifiError(503) && !ApiStatus::isWifiError(-1) &&
        !ApiStatus::isWifiError(ApiStatus::jsonError(DeserializationError::InvalidInput)),
        "other errors are not Wi-Fi failures");
}

void calendarResponsesPreserveOrReplaceCache()
{
  for (const char *body : {"{", "{}", R"({"items":[{}]})",
       R"({"items":[{"summary":"Partial","start":{"date":"2026-09-09"}},{}]})"})
  {
    Fixture fixture;
    gcal_resp_t calendar;
    calendar.events.push_back({"Cached event", "8 Sep"});
    for (int i = 0; i < 3; ++i) httpResponses.push_back({200, body});
    check(getNextEvents(fixture.client, calendar, 1788793200) != 200, "invalid calendar rejected");
    check(calendar.events.size() == 1 && calendar.events[0].summary == "Cached event",
          "invalid calendar preserves complete cache");
    fixture.checkAttempts(3);
  }
  Fixture fixture;
  gcal_resp_t calendar;
  calendar.events.push_back({"Cached event", "8 Sep"});
  httpResponses.push_back({200, R"({"items":[]})"});
  check(getNextEvents(fixture.client, calendar, 1788793200) == 200 && calendar.events.empty(),
        "valid empty calendar clears cached events");
  fixture.checkAttempts(1);
}
} // namespace

int main()
{
  allEndpointsUseSharedTransport();
  retriesRecoverAndCleanUp();
  failedAttemptsPreserveQuote();
  initializationFailureCleansUp();
  avoidImmediateRetries();
  wifiFailuresStopRequests();
  calendarResponsesPreserveOrReplaceCache();
  return failures ? 1 : 0;
}
