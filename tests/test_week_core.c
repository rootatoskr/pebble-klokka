#include <stdbool.h>
#include <stdio.h>

#include "runner.h"
#include "week_core.h"

static const int MONTH_DAYS[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

static bool prv_leap(int year) {
  return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

// The week of a calendar date; ``month`` is 1-12. Days are counted from Thursday, 1 January 1970.
static int prv_week(int year, int month, int day) {
  int days = 0;
  for (int y = 1970; y < year; y++) {
    days += prv_leap(y) ? 366 : 365;
  }
  int yday = day - 1;
  for (int m = 1; m < month; m++) {
    yday += MONTH_DAYS[m - 1] + (m == 2 && prv_leap(year));
  }
  return week_number(year, yday, (days + yday + 4) % 7);
}

static void test_year_boundaries(void) {
  // 2020 has 53 weeks and 2021 starts on a Friday.
  CHECK(prv_week(2020, 12, 27) == 52);
  CHECK(prv_week(2020, 12, 28) == 53);
  CHECK(prv_week(2020, 12, 31) == 53);
  CHECK(prv_week(2021, 1, 1) == 53);
  CHECK(prv_week(2021, 1, 3) == 53);
  CHECK(prv_week(2021, 1, 4) == 1);
  // 2023 starts on a Sunday.
  CHECK(prv_week(2022, 12, 31) == 52);
  CHECK(prv_week(2023, 1, 1) == 52);
  CHECK(prv_week(2023, 1, 2) == 1);
  // 2025 starts on a Wednesday: its first week begins in 2024.
  CHECK(prv_week(2024, 12, 28) == 52);
  CHECK(prv_week(2024, 12, 29) == 52);
  CHECK(prv_week(2024, 12, 30) == 1);
  CHECK(prv_week(2024, 12, 31) == 1);
  CHECK(prv_week(2025, 1, 1) == 1);
  CHECK(prv_week(2025, 12, 28) == 52);
  CHECK(prv_week(2025, 12, 29) == 1);
  // 2026 starts on a Thursday and has 53 weeks.
  CHECK(prv_week(2026, 1, 1) == 1);
  CHECK(prv_week(2026, 12, 7) == 50);
  CHECK(prv_week(2026, 12, 27) == 52);
  CHECK(prv_week(2026, 12, 28) == 53);
  CHECK(prv_week(2027, 1, 3) == 53);
  CHECK(prv_week(2027, 1, 4) == 1);
}

// Walks through every day from 1970 to 2100. Independent of the formula: every Monday starts the
// next week, and the week that has 4 January is the first one.
static void test_every_day(void) {
  int weekday = 4;
  int week = 1;
  int days = 0;
  int long_years = 0;
  for (int year = 1970; year <= 2100; year++) {
    int yday = 0;
    for (int month = 1; month <= 12; month++) {
      int month_days = MONTH_DAYS[month - 1] + (month == 2 && prv_leap(year));
      for (int day = 1; day <= month_days; day++) {
        if (weekday == 1) {
          // The Monday of the week with 4 January is from 29 December to 4 January.
          bool first = (month == 12 && day >= 29) || (month == 1 && day <= 4);
          week = first ? 1 : week + 1;
          long_years += week == 53;
        }
        CHECK(week_number(year, yday, weekday) == week);
        weekday = (weekday + 1) % 7;
        yday++;
        days++;
      }
    }
  }
  CHECK(days == 47847);
  printf("%d days checked, %d years with 53 weeks\n", days, long_years);
}

void run_week_core_tests(void) {
  RUN(test_year_boundaries);
  RUN(test_every_day);
}
