#include <string.h>

#include "date_core.h"
#include "runner.h"

static int prv_is(Language language, int weekday, int day, int month, const char *expected) {
  char text[DATE_SIZE];
  date_format(text, sizeof(text), language, weekday, day, month);
  return strcmp(text, expected) == 0;
}

static void test_date(void) {
  CHECK(prv_is(LANGUAGE_ENGLISH, 0, 6, 11, "SUN 6 DEC"));
  CHECK(prv_is(LANGUAGE_NORWEGIAN, 0, 6, 11, "SØN 6. DES"));
  CHECK(prv_is(LANGUAGE_ENGLISH, 4, 31, 4, "THU 31 MAY"));
  CHECK(prv_is(LANGUAGE_NORWEGIAN, 6, 17, 4, "LØR 17. MAI"));
  CHECK(prv_is(LANGUAGE_ENGLISH, 1, 17, 2, "MON 17 MAR"));
  CHECK(prv_is(LANGUAGE_NORWEGIAN, 1, 17, 2, "MAN 17. MAR"));
  CHECK(prv_is(LANGUAGE_ENGLISH, 3, 9, 2, "WED 9 MAR"));
  CHECK(prv_is(LANGUAGE_ENGLISH, 3, 10, 2, "WED 10 MAR"));
  CHECK(prv_is(LANGUAGE_NORWEGIAN, 3, 9, 2, "ONS 9. MAR"));
  CHECK(prv_is(LANGUAGE_NORWEGIAN, 3, 10, 2, "ONS 10. MAR"));
}

static void test_every_date_fits(void) {
  for (int language = 0; language < LANGUAGE_COUNT; language++) {
    for (int weekday = 0; weekday < 7; weekday++) {
      for (int month = 0; month < 12; month++) {
        for (int day = 1; day <= 31; day++) {
          char text[64];
          date_format(text, sizeof(text), (Language)language, weekday, day, month);
          CHECK(strlen(text) < DATE_SIZE);
          // Three letters, one or two digits, three letters; Norwegian has a full stop after the
          // digits, and "Ø" takes two bytes.
          size_t length = day < 10 ? 9 : 10;
          length += language == LANGUAGE_NORWEGIAN ? 1 : 0;
          length += strstr(text, "Ø") ? 1 : 0;
          CHECK(strlen(text) == length);
        }
      }
    }
  }
}

void run_date_core_tests(void) {
  RUN(test_date);
  RUN(test_every_date_fits);
}
