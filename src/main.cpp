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
#include "dashboard_state.h"
#include "display_helper.h"
#include "client_utils.h"
#include "renderer.h"
#include "sensor_manager.h"

WiFiClientSecure client;
SensorManager sensorManager;
DashboardState dashboard;

void initLED()
{
  pinMode(PIN_LED, OUTPUT);
  pinMode(0, OUTPUT);
}

void updateDisplay()
{
  myScreen.clear();
  drawCurrentConditions(dashboard.weather.current, dashboard.weather.daily[0],
                        dashboard.commuteToDestination1, dashboard.commuteToDestination2,
                        dashboard.indoor);
  drawLocationDate(CITY_STRING, dashboard.currentTime);
  drawForecast(dashboard.weather.daily, dashboard.currentTime);
  drawDashboard(dashboard.quote, dashboard.calendar, dashboard.wifiRssi,
                dashboard.currentTime);
  myScreen.flush();
}

void fetchInfo(bool complete = true)
{
  updateLocalTime(&dashboard.currentTime);
  getOWMonecall(client, dashboard.weather);
  if (complete)
  {
    getStoicQuote(client, dashboard.quote);
    getNextEvents(client, dashboard.calendar);
  }
  getGoogleMapsDistance(client, GM_HOME, GM_DEST_1, dashboard.commuteToDestination1);
  getGoogleMapsDistance(client, GM_HOME, GM_DEST_2, dashboard.commuteToDestination2);
  sensorManager.readMeasuredValues(dashboard.indoor);
}

void setup()
{
  Serial.begin(115200);
  initLED();
  sensorManager.initSensor();
  wl_status_t wifiStatus = startWiFi(dashboard.wifiRssi);
  initDisplay();
  client.setInsecure();

  if (wifiStatus == WL_CONNECTED)
  {
    fetchInfo();
  }
  updateDisplay();

  dashboard.lastUpdateTime = dashboard.currentTime;
}

void loop()
{
  digitalWrite(PIN_LED, HIGH);
  delay(500);
  digitalWrite(PIN_LED, LOW);
  delay(500);

  updateLocalTime(&dashboard.currentTime);
  bool isNewDay = dashboard.lastUpdateTime.tm_mday != dashboard.currentTime.tm_mday;
  bool isUpdateHourWindow = dashboard.currentTime.tm_hour >= 6 && dashboard.currentTime.tm_hour <= 22; // Update between 6 AM and 10 PM
  bool needsHourlyUpdate = dashboard.lastUpdateTime.tm_hour < dashboard.currentTime.tm_hour || isNewDay;

  if (isUpdateHourWindow && needsHourlyUpdate)
  {
    if (WiFi.status() != WL_CONNECTED)
    {
      dashboard.wifiRssi = 0;
      startWiFi(dashboard.wifiRssi);
    }

    if (WiFi.status() == WL_CONNECTED)
    {
      digitalWrite(0, HIGH);
      fetchInfo(isNewDay);
    }

    updateDisplay();
    dashboard.lastUpdateTime = dashboard.currentTime;
  }
}
