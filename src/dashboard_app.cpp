#include "dashboard_app.h"

#include <Arduino.h>

#include "client_utils.h"
#include "config.h"
#include "display_helper.h"
#include "renderer.h"

void DashboardApp::init()
{
  serialConsole_.begin();
  serialConsole_.info("app", "starting dashboard");
  initLed();
  clockService_.begin();
  sensorManager_.initSensor();
  wl_status_t wifiStatus = networkManager_.connect();
  state_.wifiRssi = networkManager_.rssi();
  initDisplay();
  client_.setInsecure();

  recordRefreshAttempt();
  lastRefreshResult_.wifiConnected = wifiStatus == WL_CONNECTED;
  if (wifiStatus == WL_CONNECTED)
  {
    lastRefreshResult_ = fetchInfo(true);
    if (lastRefreshResult_.essentialDataSucceeded())
    {
      state_.lastSuccessfulUpdateTime = state_.currentTime;
    }
  }
  updateDisplay();
  serialConsole_.tick(state_, lastRefreshResult_, networkManager_);
}

void DashboardApp::tick()
{
  digitalWrite(PIN_LED, HIGH);
  delay(500);
  digitalWrite(PIN_LED, LOW);
  delay(500);

  clockService_.update(state_.currentTime);
  bool isNewDay = state_.lastSuccessfulUpdateTime.tm_mday != state_.currentTime.tm_mday;
  bool isUpdateHourWindow = state_.currentTime.tm_hour >= 6 && state_.currentTime.tm_hour <= 22;
  bool needsHourlyUpdate = state_.lastSuccessfulUpdateTime.tm_hour < state_.currentTime.tm_hour || isNewDay;

  if (isUpdateHourWindow && needsHourlyUpdate && refreshRetryDue())
  {
    recordRefreshAttempt();

    if (!networkManager_.isConnected())
    {
      networkManager_.connect();
      state_.wifiRssi = networkManager_.rssi();
    }

    if (networkManager_.isConnected())
    {
      digitalWrite(PIN_UPDATE_STATUS, HIGH);
      lastRefreshResult_ = fetchInfo(isNewDay);
      if (lastRefreshResult_.essentialDataSucceeded())
      {
        state_.lastSuccessfulUpdateTime = state_.currentTime;
      }
    }

    updateDisplay();
  }

  serialConsole_.tick(state_, lastRefreshResult_, networkManager_);
}

void DashboardApp::initLed()
{
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_UPDATE_STATUS, OUTPUT);
}

void DashboardApp::updateDisplay()
{
  state_.wifiRssi = networkManager_.rssi();
  myScreen.clear();
  drawCurrentConditions(state_.weather.current, state_.weather.daily[0],
                        state_.commuteToDestination1, state_.commuteToDestination2,
                        state_.indoor);
  drawLocationDate(CITY_STRING, state_.currentTime);
  drawForecast(state_.weather.daily, state_.currentTime);
  drawDashboard(state_.quote, state_.calendar,
                state_.hasCachedDailyContent, state_.wifiRssi,
                state_.currentTime);
  myScreen.flush();
}

DashboardRefreshResult DashboardApp::fetchInfo(bool complete)
{
  DashboardRefreshResult result;
  result.attempted = true;
  result.attemptedAtMs = lastRefreshAttemptMs_;
  result.wifiConnected = networkManager_.isConnected();
  result.timeUpdated = clockService_.update(state_.currentTime);
  result.weatherStatus = getOWMonecall(client_, state_.weather);
  result.optionalContentRequested = complete;
  if (complete)
  {
    result.quoteStatus = getStoicQuote(client_, state_.quote);
    result.calendarStatus = getNextEvents(client_, state_.calendar,
                                          clockService_.epochTime());
    if (result.dailyContentSucceeded())
    {
      state_.hasCachedDailyContent = true;
    }
  }
  result.commuteToDestination1Status =
      getGoogleMapsDistance(client_, GM_HOME, GM_DEST_1, state_.commuteToDestination1);
  result.commuteToDestination2Status =
      getGoogleMapsDistance(client_, GM_HOME, GM_DEST_2, state_.commuteToDestination2);
  result.sensorStatus = sensorManager_.readMeasuredValues(state_.indoor);
  return result;
}

bool DashboardApp::refreshRetryDue() const
{
  return !hasAttemptedRefresh_ ||
         millis() - lastRefreshAttemptMs_ >= REFRESH_RETRY_INTERVAL_MS;
}

void DashboardApp::recordRefreshAttempt()
{
  lastRefreshResult_ = DashboardRefreshResult{};
  lastRefreshAttemptMs_ = millis();
  lastRefreshResult_.attempted = true;
  lastRefreshResult_.attemptedAtMs = lastRefreshAttemptMs_;
  hasAttemptedRefresh_ = true;
}
