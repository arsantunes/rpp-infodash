/* Copyright (C) 2026 Arthur Antunes; SPDX-License-Identifier: GPL-3.0-or-later */

#include "app/refresh_policy.h"

#include <cstdio>

int main()
{
  RefreshPolicy policy;
  tm last{};
  tm current{};
  last.tm_mday = current.tm_mday = 1;
  last.tm_hour = 9;
  current.tm_hour = 10;
  int failures = 0;
  auto check = [&](bool result, const char *name) {
    if (!result) { std::fprintf(stderr, "FAIL: %s\n", name); ++failures; }
  };

  check(policy.shouldRefresh(last, current, true, 0), "first refresh is due");
  policy.recordAttempt(0);
  check(!policy.shouldRefresh(last, current, true, 1), "retry interval limits attempts");
  check(policy.shouldRefresh(last, current, false, RefreshPolicy::retryIntervalMs),
        "missing weather retries after interval");
  check(policy.needsDailyContent(last, current, false, true), "missing calendar requests daily content");
  check(!policy.needsDailyContent(last, current, true, true), "cached daily content is reused");
  current.tm_mday = 2;
  check(policy.needsDailyContent(last, current, true, true), "new day requests daily content");
  return failures ? 1 : 0;
}
