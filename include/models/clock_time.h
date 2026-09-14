/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <ctime>

inline bool isClockValid(const tm &time)
{
  return time.tm_year > 70;
}

inline bool isSameDate(const tm &left, const tm &right)
{
  return left.tm_year == right.tm_year && left.tm_mon == right.tm_mon &&
      left.tm_mday == right.tm_mday;
}
