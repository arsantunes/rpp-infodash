/* Client side utility declarations for rpp-infodash.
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

#ifndef __CLIENT_UTILS_H__
#define __CLIENT_UTILS_H__

#include <Arduino.h>
#include "api_response.h"
#include "config.h"
#include <WiFiClient.h>
// #include <WiFiClientSecure.h>

wl_status_t startWiFi(int &wifiRSSI);
void killWiFi();
bool updateLocalTime(tm *timeInfo);
int getOWMonecall(WiFiClientSecure &client, owm_resp_onecall_t &r);
int getGoogleMapsDistance(WiFiClientSecure &client, const String &origin, const String &destination, gmaps_resp_t &r);
int getStoicQuote(WiFiClientSecure &client, stoic_quote_t &quote);
int getNextEvents(WiFiClientSecure &client, gcal_resp_t &response);

#endif
