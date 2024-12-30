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
int rxStatus;
tm timeInfo = {};

SensorManager sensorManager;
SensorData sensorData;

void initLED()
{
  pinMode(PIN_LED, OUTPUT);
}

void setup()
{
  Serial.begin(115200);
  // while (!Serial)
  // {
  //   delay(100);
  // }

  initLED();
  sensorManager.initSensor();
  startWiFi(wifiRSSI);
  initDisplay();

  client.setInsecure();
  updateLocalTime(&timeInfo);
  rxStatus = getOWMonecall(client, owm_onecall);
  rxStatus = getGoogleMapsDistance(client, GM_HOME, GM_DEST_1, gm_distanceResponse_1);
  rxStatus = getGoogleMapsDistance(client, GM_HOME, GM_DEST_2, gm_distanceResponse_2);
  rxStatus = getStoicQuote(client, quote_response);
  rxStatus = getNextEvents(client, gc_response);
  sensorManager.readMeasuredValues(sensorData);

  drawCurrentConditions(owm_onecall.current, owm_onecall.daily[0], gm_distanceResponse_1, gm_distanceResponse_2, sensorData);
  drawLocationDate(CITY_STRING, timeInfo);
  drawForecast(owm_onecall.daily, timeInfo);
  drawDashboard(quote_response, gc_response, wifiRSSI, timeInfo);
  myScreen.flush();
}

void loop()
{
  digitalWrite(PIN_LED, HIGH);
  delay(500);
  digitalWrite(PIN_LED, LOW);
  delay(500);
}
