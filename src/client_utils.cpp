/* Client side utilities for rpp-infodash.
 *
 * Current work:
 * Copyright (C) 2024-2025 Arthur Antunes
 *
 * Based on original work:
 * Copyright (C) 2022-2024  Luke Marzen
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

// arduino/esp32 libraries
#include <Arduino.h>
#include <HTTPClient.h>
#include <time.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <NTPClient.h>
#include <WiFiClientSecure.h>

// additional libraries
#include <ArduinoJson.h>

// header files
#include "config.h"
#include "api_response.h"
#include "client_utils.h"
#include "config.h"

// NTP setup
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", UTC_IN_SECONDS, 600000); // Update every 10 minutes

/* Power-on and connect WiFi.
 * Takes int parameter to store WiFi RSSI, or “Received Signal Strength
 * Indicator"
 *
 * Returns WiFi status.
 */
wl_status_t startWiFi(int &wifiRSSI)
{
  WiFi.mode(WIFI_STA);
  Serial.printf("%s '%s'", "Connecting to: ", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  // timeout if WiFi does not connect in WIFI_TIMEOUT ms from now
  unsigned long timeout = millis() + 30000;
  uint8_t connection_status = WiFi.status();

  while ((connection_status != WL_CONNECTED) && (millis() < timeout))
  {
    Serial.print(".");
    delay(500);
    connection_status = WiFi.status();
  }
  Serial.println();

  if (connection_status == WL_CONNECTED)
  {
    wifiRSSI = WiFi.RSSI(); // get WiFi signal strength now, because the WiFi
                            // will be turned off to save power!
    Serial.println("IP: " + WiFi.localIP().toString());
  }
  else
  {
    Serial.printf("%s '%s'\n", "COULD_NOT_CONNECT_TO: ", WIFI_SSID);
    return WL_CONNECT_FAILED;
  }
  return WL_CONNECTED;
} // startWiFi

/* Disconnect and power-off WiFi.
 */
void killWiFi()
{
  WiFi.disconnect();
  WiFi.mode(WIFI_OFF);
} // killWiFi

/* Prints the local time to serial monitor.
 *
 * Returns true if getting local time was a success, otherwise false.
 */
bool updateLocalTime(tm *timeInfo)
{
  // Sync time with NTP server
  timeClient.update();

  // Check if NTP client has valid time
  if (!timeClient.isTimeSet())
  {
    Serial.println("Failed to update time from NTP. " + timeClient.getFormattedTime());
    return false;
  }

  // Convert epoch time to struct tm
  time_t rawTime = timeClient.getEpochTime();
  gmtime_r(&rawTime, timeInfo); // Use gmtime_r for thread-safe conversion

  return true;
} // printLocalTime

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
  String uri = "/data/3.0/onecall?lat=" + LAT + "&lon=" + LON + "&appid=" + OWM_APIKEY + "&units=standard&exclude=minutely";
#if !DISPLAY_ALERTS
  // exclude alerts
  uri += ",alerts";
#endif

  Serial.print("Attempting HTTP request: ");
  Serial.println(": " + uri);
  int httpResponse = 0;
  while (!rxSuccess && attempts < 3)
  {
    uint8_t connection_status = WiFi.status();
    if (connection_status != WL_CONNECTED)
    {
      // -512 offset distinguishes these errors from httpClient errors
      return -512 - static_cast<int>(connection_status);
    }

    HTTPClient http;
    http.setTimeout(5000);        // default 5000ms
    http.begin(client, OWM_ENDPOINT, 443, uri);
    httpResponse = http.GET();
    if (httpResponse == HTTP_CODE_OK)
    {
      jsonErr = deserializeOneCall(http.getStream(), r);
      if (jsonErr)
      {
        // offset distinguishes these errors from httpClient errors
        httpResponse = - static_cast<int>(jsonErr.code());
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

  Serial.print("Attempting HTTP request: ");
  Serial.println(uri);

  int httpResponse = 0;
  while (!rxSuccess && attempts < 3)
  {
    // Check Wi-Fi connection status
    uint8_t connection_status = WiFi.status();
    if (connection_status != WL_CONNECTED)
    {
      // offset distinguishes these errors from HTTP client errors
      return - static_cast<int>(connection_status);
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

    if (httpResponse == HTTP_CODE_OK)
    {
      jsonErr = deserializeGoogleMapsResponse(http.getStream(), r);
      if (jsonErr)
      {
        // -256 offset distinguishes these errors from httpClient errors
        httpResponse = - static_cast<int>(jsonErr.code());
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

    if (httpResponse == HTTP_CODE_OK)
    {
      // Deserialize the JSON response
      StaticJsonDocument<512> doc; // Adjust size if needed
      jsonErr = deserializeJson(doc, http.getStream());

      if (!jsonErr)
      {
        quote.text = doc["text"].as<String>();
        quote.author = doc["author"].as<String>();
        rxSuccess = true;
        Serial.println( quote.text + " " + quote.author);
      }
      else
      {
        Serial.println("Failed to parse JSON response");
        httpResponse = - static_cast<int>(jsonErr.code());
      }
    }

    http.end();
    client.stop();
    Serial.println("Attempt #" + String(attempts) + " Result: " + String(httpResponse));
    ++attempts;
  }

  return httpResponse;
} // getStoicQuote

int getNextEvents(WiFiClientSecure &client, gcal_resp_t &response)
{
  // Get the current time in RFC3339 format
  time_t rawTime = timeClient.getEpochTime();
  struct tm *ptm = gmtime(&rawTime);
  char timeMin[25];
  strftime(timeMin, sizeof(timeMin), "%Y-%m-%dT%H:%M:%SZ", ptm);

  String uri = "/calendar/v3/calendars/" + GC_CALENDAR + "/events?key=" + GC_APIKEY + "&maxResults=2&orderBy=startTime&singleEvents=true&timeMin=" + timeMin;

  Serial.print("Attempting Google Calendar request: ");
  Serial.println(uri);

  int attempts = 0;
  bool rxSuccess = false;
  DeserializationError jsonErr = {};
  int httpResponse = 0;
  response = gcal_resp_t();

  while (!rxSuccess && attempts < 3)
  {
    uint8_t connection_status = WiFi.status();
    if (connection_status != WL_CONNECTED)
    {
      return - static_cast<int>(connection_status);
    }

    HTTPClient http;
    http.setTimeout(5000); // 5000ms timeout

    if (!http.begin(client, String("https://www.googleapis.com") + uri))
    {
      Serial.println("Failed to initialize HTTP request");
      return -1;
    }

    httpResponse = http.GET(); // Perform the GET request

    if (httpResponse == HTTP_CODE_OK)
    {
      jsonErr = deserializeGoogleCalendarResponse(http.getStream(), response);

      if (!jsonErr)
      {
        rxSuccess = true;
      }
      else
      {
        Serial.println("Failed to parse JSON response");
        httpResponse = - static_cast<int>(jsonErr.code());
      }
    }

    http.end();
    client.stop();
    Serial.println("Attempt #" + String(attempts) + " Result: " + String(httpResponse));
    ++attempts;
  }

  return httpResponse;
} // getNextEvents
