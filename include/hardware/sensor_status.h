/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <cstdint>

namespace SensorStatus
{
// Application status for a sensor that never reports a ready measurement.
constexpr uint16_t readinessTimeout = 0xffff;
}
