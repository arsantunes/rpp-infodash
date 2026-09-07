/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <Arduino.h>
#include "app/dashboard_app.h"

DashboardApp app;

void setup()
{
  app.init();
}

void loop()
{
  app.tick();
}
