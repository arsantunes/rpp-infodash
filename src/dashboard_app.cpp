#include "dashboard_app.h"

#include <Arduino.h>

#include "client_utils.h"
#include "config.h"
#include "display_helper.h"
#include "renderer.h"

void DashboardApp::init()
{
  Serial.begin(115200);
  initLed();
  sensorManager_.initSensor();
  wl_status_t wifiStatus = startWiFi(state_.wifiRssi);
  initDisplay();
  client_.setInsecure();

  if (wifiStatus == WL_CONNECTED)
  {
    fetchInfo(true);
  }
  updateDisplay();

  state_.lastUpdateTime = state_.currentTime;
}

void DashboardApp::tick()
{
  digitalWrite(PIN_LED, HIGH);
  delay(500);
  digitalWrite(PIN_LED, LOW);
  delay(500);

  updateLocalTime(&state_.currentTime);
  bool isNewDay = state_.lastUpdateTime.tm_mday != state_.currentTime.tm_mday;
  bool isUpdateHourWindow = state_.currentTime.tm_hour >= 6 && state_.currentTime.tm_hour <= 22;
  bool needsHourlyUpdate = state_.lastUpdateTime.tm_hour < state_.currentTime.tm_hour || isNewDay;

  if (isUpdateHourWindow && needsHourlyUpdate)
  {
    if (WiFi.status() != WL_CONNECTED)
    {
      state_.wifiRssi = 0;
      startWiFi(state_.wifiRssi);
    }

    if (WiFi.status() == WL_CONNECTED)
    {
      digitalWrite(0, HIGH);
      fetchInfo(isNewDay);
    }

    updateDisplay();
    state_.lastUpdateTime = state_.currentTime;
  }
}

void DashboardApp::initLed()
{
  pinMode(PIN_LED, OUTPUT);
  pinMode(0, OUTPUT);
}

void DashboardApp::updateDisplay()
{
  myScreen.clear();
  drawCurrentConditions(state_.weather.current, state_.weather.daily[0],
                        state_.commuteToDestination1, state_.commuteToDestination2,
                        state_.indoor);
  drawLocationDate(CITY_STRING, state_.currentTime);
  drawForecast(state_.weather.daily, state_.currentTime);
  drawDashboard(state_.quote, state_.calendar, state_.wifiRssi,
                state_.currentTime);
  myScreen.flush();
}

void DashboardApp::fetchInfo(bool complete)
{
  updateLocalTime(&state_.currentTime);
  getOWMonecall(client_, state_.weather);
  if (complete)
  {
    getStoicQuote(client_, state_.quote);
    getNextEvents(client_, state_.calendar);
  }
  getGoogleMapsDistance(client_, GM_HOME, GM_DEST_1, state_.commuteToDestination1);
  getGoogleMapsDistance(client_, GM_HOME, GM_DEST_2, state_.commuteToDestination2);
  sensorManager_.readMeasuredValues(state_.indoor);
}
