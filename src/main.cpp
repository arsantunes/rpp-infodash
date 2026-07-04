/* Main for rpp-infodash.
 *
 * Original work:
 * Copyright (C) 2024-2025 Arthur Antunes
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

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <Adafruit_GFX.h>
#include <PDLS_EXT3_Basic_Global.h>
#undef min

#include "config.h"
#include "display_helper.h"
#include "client_utils.h"
#include "renderer.h"
#include "sensor_manager.h"

int wifiRSSI = 0;
WiFiClientSecure client;
owm_resp_onecall_t owm_onecall;
gmaps_resp_t gm_distanceResponse_1;
gmaps_resp_t gm_distanceResponse_2;
stoic_quote_t quote_response;
gcal_resp_t gc_response;
SensorManager sensorManager;
SensorData sensorData;
int rxStatus;
tm timeInfo = {};
tm lastUpdateTime = {};

void initLED()
{
  pinMode(PIN_LED, OUTPUT);
  pinMode(0, OUTPUT);
}

void updateDisplay()
{
  myScreen.clear();
  drawCurrentConditions(owm_onecall.current, owm_onecall.daily[0], gm_distanceResponse_1, gm_distanceResponse_2, sensorData);
  drawLocationDate(CITY_STRING, timeInfo);
  drawForecast(owm_onecall.daily, timeInfo);
  drawDashboard(quote_response, gc_response, wifiRSSI, timeInfo);
  myScreen.flush();
}

void fetchInfo(bool complete = true)
{
  updateLocalTime(&timeInfo);
  rxStatus = getOWMonecall(client, owm_onecall);
  if (complete)
  {
    rxStatus = getStoicQuote(client, quote_response);
    rxStatus = getNextEvents(client, gc_response);
  }
  rxStatus = getGoogleMapsDistance(client, GM_HOME, GM_DEST_1, gm_distanceResponse_1);
  rxStatus = getGoogleMapsDistance(client, GM_HOME, GM_DEST_2, gm_distanceResponse_2);
  sensorManager.readMeasuredValues(sensorData);
}

void setup()
{
  Serial.begin(115200);
  initLED();
  sensorManager.initSensor();
  wl_status_t wifiStatus = startWiFi(wifiRSSI);
  initDisplay();
  client.setInsecure();

  if (wifiStatus == WL_CONNECTED)
  {
    fetchInfo();
  }
  updateDisplay();

  lastUpdateTime = timeInfo;
}

void loop()
{
  digitalWrite(PIN_LED, HIGH);
  delay(500);
  digitalWrite(PIN_LED, LOW);
  delay(500);

  updateLocalTime(&timeInfo);
  bool isNewDay = lastUpdateTime.tm_mday != timeInfo.tm_mday;
  bool isUpdateHourWindow = timeInfo.tm_hour >= 6 && timeInfo.tm_hour <= 22; // Update between 6 AM and 10 PM
  bool needsHourlyUpdate = lastUpdateTime.tm_hour < timeInfo.tm_hour || isNewDay;

  if (isUpdateHourWindow && needsHourlyUpdate)
  {
    if (WiFi.status() != WL_CONNECTED)
    {
      wifiRSSI = 0;
      startWiFi(wifiRSSI);
    }

    if (WiFi.status() == WL_CONNECTED)
    {
      digitalWrite(0, HIGH);
      fetchInfo(isNewDay);
    }

    updateDisplay();
    lastUpdateTime = timeInfo;
  }
}
