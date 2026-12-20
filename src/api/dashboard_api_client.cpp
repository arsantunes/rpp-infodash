/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "api/dashboard_api_client.h"

#include <HTTPClient.h>
#include <WiFiClientSecure.h>

#include "api/api_status.h"
#include "config.h"

namespace
{
constexpr int maxAttempts = 3;
constexpr uint16_t requestTimeoutMs = 5000;
constexpr uint32_t retryBackoffMs = 1000;

template<typename Response>
int requestJson(WiFiClientSecure &client, const String &url, Response &response,
                DeserializationError (*parse)(WiFiClient &, Response &))
{
  int status = ApiStatus::initializationFailed;
  for (int attempt = 0; attempt < maxAttempts; ++attempt)
  {
    if (attempt > 0) delay(retryBackoffMs * attempt);
    const uint8_t connectionStatus = WiFi.status();
    if (connectionStatus != WL_CONNECTED)
      return ApiStatus::wifiError(connectionStatus);

    Serial.printf("[http] attempt %d/%d; free heap: %d bytes\n",
                  attempt + 1, maxAttempts, rp2040.getFreeHeap());
    HTTPClient http;
    http.setTimeout(requestTimeoutMs);
    // Parsers consume JSON directly; HTTP/1.0 avoids chunked transfer framing.
    http.useHTTP10(true);
    const bool initialized = http.begin(client, url);
    if (initialized)
    {
      status = http.GET();
      if (status == HTTP_CODE_OK)
      {
        const DeserializationError error = parse(http.getStream(), response);
        if (error)
        {
          status = ApiStatus::jsonError(static_cast<int>(error.code()));
          Serial.printf("[json] %s\n", error.c_str());
        }
      }
    }
    else
    {
      status = ApiStatus::initializationFailed;
      Serial.println("[http] failed to initialize request");
    }

    http.end();
    client.stop();
    Serial.printf("[http] status: %d; free heap: %d bytes\n", status, rp2040.getFreeHeap());
    // Repeating the same redirect, bad credentials or rate limit immediately wastes requests.
    if (!initialized || status == HTTP_CODE_OK ||
        (status >= 300 && status < 500 && status != 408)) return status;
  }
  return status;
}
} // namespace

int getOWMonecall(WiFiClientSecure &client, owm_resp_onecall_t &response)
{
  String url = String("https://") + OWM_ENDPOINT + "/data/3.0/onecall?lat=" + LAT +
      "&lon=" + LON + "&appid=" + OWM_APIKEY + "&units=standard&exclude=minutely,hourly";
#if !DISPLAY_ALERTS
  url += ",alerts";
#endif
  Serial.println("[weather] requesting current conditions");
  return requestJson(client, url, response, deserializeOneCall);
}

int getGoogleMapsDistance(WiFiClientSecure &client, const String &origin,
                          const String &destination, gmaps_resp_t &response)
{
  const String url = String("https://") + GM_ENDPOINT +
      "/maps/api/distancematrix/json?origins=" + origin + "&destinations=" + destination +
      "&mode=driving&key=" + GM_APIKEY + "&units=metric&departure_time=now";
  Serial.println("[commute] requesting travel time");
  return requestJson(client, url, response, deserializeGoogleMapsResponse);
}

int getStoicQuote(WiFiClientSecure &client, stoic_quote_t &quote)
{
  Serial.println("[quote] requesting daily quote");
  return requestJson(client, "https://www.stoic-quotes.com/api/quote", quote,
                     deserializeStoicQuote);
}

int getNextEvents(WiFiClientSecure &client, gcal_resp_t &response, time_t currentTime)
{
  tm timeInfo{};
  gmtime_r(&currentTime, &timeInfo);
  char timeMin[25];
  strftime(timeMin, sizeof(timeMin), "%Y-%m-%dT%H:%M:%SZ", &timeInfo);

  const String url = String("https://www.googleapis.com/calendar/v3/calendars/") +
      GC_CALENDAR + "/events?key=" + GC_APIKEY +
      "&maxResults=2&orderBy=startTime&singleEvents=true&timeMin=" + timeMin;
  Serial.println("[calendar] requesting upcoming events");
  return requestJson(client, url, response, deserializeGoogleCalendarResponse);
}
