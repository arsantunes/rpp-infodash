/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * Copyright (C) 2022-2024 Luke Marzen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef DASHBOARD_API_CLIENT_H
#define DASHBOARD_API_CLIENT_H

#include <Arduino.h>
#include <ctime>
#include <WiFi.h>

#include "api/api_response.h"

int getOWMonecall(WiFiClientSecure &client, owm_resp_onecall_t &r);
int getGoogleMapsDistance(WiFiClientSecure &client, const String &origin, const String &destination, gmaps_resp_t &r);
int getStoicQuote(WiFiClientSecure &client, stoic_quote_t &quote);
int getNextEvents(WiFiClientSecure &client, gcal_resp_t &response, time_t currentTime);

#endif
