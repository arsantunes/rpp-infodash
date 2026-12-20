/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <cmath>
#include <ctime>

#include "api/api_response.h"
#include "models/sensor_data.h"

struct DashboardState
{
    owm_resp_onecall_t weather{};
    gmaps_resp_t commuteToDestination1;
    gmaps_resp_t commuteToDestination2;
    stoic_quote_t quote;
    gcal_resp_t calendar;
    SensorData indoor{};
    bool hasIndoorReadings = false;

    bool hasCalendarResponse = false;
    int wifiRssi = 0;
    tm currentTime = {};
    tm lastSuccessfulUpdateTime = {};
    tm lastSuccessfulQuoteTime = {};

    bool hasIndoorTemperature() const
    {
        return hasIndoorReadings && std::isfinite(indoor.ambientTemperature);
    }
};
