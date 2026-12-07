#include "week_core.h"

static int prv_days_in_year(int year) {
  return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0 ? 366 : 365;
}

int week_number(int year, int yday, int weekday) {
  // A week belongs to the year of its Thursday.
  int thursday = yday - (weekday + 6) % 7 + 3;
  if (thursday < 0) {
    thursday += prv_days_in_year(year - 1);
  } else if (thursday >= prv_days_in_year(year)) {
    thursday -= prv_days_in_year(year);
  }
  return thursday / 7 + 1;
}
