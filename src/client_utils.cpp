/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * Copyright (C) 2022-2024 Luke Marzen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

// arduino/esp32 libraries
#include <Arduino.h>
#include <HTTPClient.h>
#include <time.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

// additional libraries
#include <ArduinoJson.h>

// header files
#include "config.h"
#include "api_response.h"
#include "client_utils.h"

/* Perform an HTTP GET request to OpenWeatherMap's "One Call" API
 * If data is received, it will be parsed and stored in the global variable
 * owm_onecall.
 *
 * Returns the HTTP Status Code.
 */
int getOWMonecall(WiFiClientSecure &client, owm_resp_onecall_t &r)
//int getOWMonecall(WiFiClientSecure &client, owm_resp_onecall_t &r)
{
  int attempts = 0;
  bool rxSuccess = false;
  DeserializationError jsonErr = {};
  String uri = "/data/3.0/onecall?lat=" + LAT + "&lon=" + LON + "&appid=" + OWM_APIKEY + "&units=standard&exclude=minutely,hourly";
#if !DISPLAY_ALERTS
  // exclude alerts
  uri += ",alerts";
#endif

  Serial.println("[weather] requesting current conditions");
  int httpResponse = 0;
  while (!rxSuccess && attempts < 3)
  {
    if (attempts > 0) delay(1000UL * attempts); // Bounded backoff between failures.
    Serial.printf("[http] attempt %d/3; free heap: %d bytes\n", attempts + 1, rp2040.getFreeHeap());
    uint8_t connection_status = WiFi.status();
    if (connection_status != WL_CONNECTED)
    {
      // -512 offset distinguishes these errors from httpClient errors
      return -512 - static_cast<int>(connection_status);
    }

    HTTPClient http;
    http.setTimeout(5000);        // default 5000ms
    http.begin(client, OWM_ENDPOINT, 443, uri, true);
    httpResponse = http.GET();
    Serial.printf("[http] status: %d; free heap: %d bytes\n", httpResponse, rp2040.getFreeHeap());
    if (httpResponse == HTTP_CODE_OK)
    {
      jsonErr = deserializeOneCall(http.getStream(), r);
      if (jsonErr)
      {
        // offset distinguishes these errors from httpClient errors
        httpResponse = -256 - static_cast<int>(jsonErr.code());
        Serial.printf("[json] %s\n", jsonErr.c_str());
      }
      rxSuccess = !jsonErr;
    }
    client.stop();
    http.end();
    Serial.println("OW Call #" + String(attempts) + " Result: " + String(httpResponse));
    ++ attempts;
  }

  return httpResponse;
} // getOWMonecall

int getGoogleMapsDistance(WiFiClientSecure &client, const String &origin, const String &destination, gmaps_resp_t &r)
{
  int attempts = 0;
  bool rxSuccess = false;
  DeserializationError jsonErr = {};
  String uri = "/maps/api/distancematrix/json?origins=" + origin + "&destinations=" + destination +
               "&mode=driving&key=" + GM_APIKEY + "&units=metric&departure_time=now";

  Serial.println("[commute] requesting travel time");

  int httpResponse = 0;
  while (!rxSuccess && attempts < 3)
  {
    if (attempts > 0) delay(1000UL * attempts); // Bounded backoff between failures.
    Serial.printf("[http] attempt %d/3; free heap: %d bytes\n", attempts + 1, rp2040.getFreeHeap());
    // Check Wi-Fi connection status
    uint8_t connection_status = WiFi.status();
    if (connection_status != WL_CONNECTED)
    {
      // offset distinguishes these errors from HTTP client errors
      return -512 - static_cast<int>(connection_status);
    }

    HTTPClient http;
    http.setTimeout(5000); // 5000ms timeout

    // Start the HTTP request
    if (!http.begin(client, String("https://") + GM_ENDPOINT + uri))
    {
      Serial.println("Failed to initialize HTTP request");
      return -1;
    }

    httpResponse = http.GET(); // Perform the GET request
    Serial.printf("[http] status: %d; free heap: %d bytes\n", httpResponse, rp2040.getFreeHeap());

    if (httpResponse == HTTP_CODE_OK)
    {
      jsonErr = deserializeGoogleMapsResponse(http.getStream(), r);
      if (jsonErr)
      {
        // -256 offset distinguishes these errors from httpClient errors
        httpResponse = -256 - static_cast<int>(jsonErr.code());
        Serial.printf("[json] %s\n", jsonErr.c_str());
      }
      rxSuccess = !jsonErr;
    }

    http.end();
    client.stop();
    Serial.println("GM Call #" + String(attempts) + " Result: " + String(httpResponse));
    ++attempts;
  }

  return httpResponse;
} // getGoogleMapsDistance

int getStoicQuote(WiFiClientSecure &client, stoic_quote_t &quote)
{
  int attempts = 0;
  bool rxSuccess = false;
  DeserializationError jsonErr = {};
  String uri = "/api/quote"; // Endpoint for the Stoic quotes API

  Serial.println("Attempting to fetch Stoic quote...");

  int httpResponse = 0;
  while (!rxSuccess && attempts < 3)
  {
    if (attempts > 0) delay(1000UL * attempts); // Bounded backoff between failures.
    Serial.printf("[http] attempt %d/3; free heap: %d bytes\n", attempts + 1, rp2040.getFreeHeap());
    // Check Wi-Fi connection status
    uint8_t connection_status = WiFi.status();
    if (connection_status != WL_CONNECTED)
    {
      // -512 offset distinguishes these errors from HTTP client errors
      return -512 - static_cast<int>(connection_status);
    }

    HTTPClient http;
    http.setTimeout(5000); // 5000ms timeout

    // Start the HTTP request
    if (!http.begin(client, String("https://www.stoic-quotes.com") + uri))
    {
      Serial.println("Failed to initialize HTTP request");
      return -1;
    }

    httpResponse = http.GET(); // Perform the GET request
    Serial.printf("[http] status: %d; free heap: %d bytes\n", httpResponse, rp2040.getFreeHeap());

    if (httpResponse == HTTP_CODE_OK)
    {
      // Deserialize the JSON response
      JsonDocument doc;
      jsonErr = deserializeJson(doc, http.getStream());

      if (!jsonErr && (!doc["text"].is<String>() || doc["text"].as<String>().length() == 0))
        jsonErr = DeserializationError::InvalidInput;
      if (!jsonErr)
      {
        quote.text = doc["text"].as<String>();
        quote.author = doc["author"].as<String>();
        rxSuccess = true;
        Serial.println("[quote] received daily quote");
      }
      else
      {
        Serial.println("Failed to parse JSON response");
        httpResponse = -256 - static_cast<int>(jsonErr.code());
        Serial.printf("[json] %s\n", jsonErr.c_str());
      }
    }

    http.end();
    client.stop();
    Serial.println("Attempt #" + String(attempts) + " Result: " + String(httpResponse));
    ++attempts;
  }

  return httpResponse;
} // getStoicQuote

int getNextEvents(WiFiClientSecure &client, gcal_resp_t &response, time_t currentTime)
{
  // Get the current time in RFC3339 format
  struct tm timeInfo;
  gmtime_r(&currentTime, &timeInfo);
  char timeMin[25];
  strftime(timeMin, sizeof(timeMin), "%Y-%m-%dT%H:%M:%SZ", &timeInfo);

  String uri = "/calendar/v3/calendars/" + GC_CALENDAR + "/events?key=" + GC_APIKEY + "&maxResults=2&orderBy=startTime&singleEvents=true&timeMin=" + timeMin;

  Serial.println("[calendar] requesting upcoming events");

  int attempts = 0;
  bool rxSuccess = false;
  DeserializationError jsonErr = {};
  int httpResponse = 0;

  while (!rxSuccess && attempts < 3)
  {
    if (attempts > 0) delay(1000UL * attempts); // Bounded backoff between failures.
    Serial.printf("[http] attempt %d/3; free heap: %d bytes\n", attempts + 1, rp2040.getFreeHeap());
    uint8_t connection_status = WiFi.status();
    if (connection_status != WL_CONNECTED)
    {
      return -512 - static_cast<int>(connection_status);
    }

    HTTPClient http;
    http.setTimeout(5000); // 5000ms timeout

    if (!http.begin(client, String("https://www.googleapis.com") + uri))
    {
      Serial.println("Failed to initialize HTTP request");
      return -1;
    }

    httpResponse = http.GET(); // Perform the GET request
    Serial.printf("[http] status: %d; free heap: %d bytes\n", httpResponse, rp2040.getFreeHeap());

    if (httpResponse == HTTP_CODE_OK)
    {
      gcal_resp_t parsedResponse;
      jsonErr = deserializeGoogleCalendarResponse(http.getStream(), parsedResponse);

      if (!jsonErr)
      {
        response = parsedResponse;
        rxSuccess = true;
      }
      else
      {
        Serial.println("Failed to parse JSON response");
        httpResponse = -256 - static_cast<int>(jsonErr.code());
        Serial.printf("[json] %s\n", jsonErr.c_str());
      }
    }

    http.end();
    client.stop();
    Serial.println("Attempt #" + String(attempts) + " Result: " + String(httpResponse));
    ++attempts;
  }

  return httpResponse;
} // getNextEvents
