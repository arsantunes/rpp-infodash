/*
 * Copyright (C) 2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "models/dashboard_refresh_result.h"
#include "models/dashboard_state.h"
#include "views/dashboard_view_data.h"

class DashboardPresenter
{
public:
  DashboardViewData present(const DashboardState &state,
                            const DashboardRefreshResult &refresh,
                            bool connected);

private:
  char date_[48] = {};
  char sunrise_[8] = {};
  char sunset_[8] = {};
  char forecastDays_[5][8] = {};
  char updatedAt_[16] = {};
};
