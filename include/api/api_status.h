/* Copyright (C) 2026 Arthur Antunes; SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once

namespace ApiStatus
{
constexpr int initializationFailed = -1;

// Preserve the existing status ranges, separate from HTTPClient errors.
constexpr int jsonError(int code)
{
  return -256 - code;
}

constexpr int wifiError(int code)
{
  return -512 - code;
}

constexpr bool isWifiError(int status)
{
  return status <= wifiError(0) && status > wifiError(256);
}
} // namespace ApiStatus
