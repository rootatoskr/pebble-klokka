#include "date_core.h"

#include <stdio.h>

static const char *const WEEKDAYS[LANGUAGE_COUNT][7] = {
    {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"},
    {"SØN", "MAN", "TIR", "ONS", "TOR", "FRE", "LØR"},
};

static const char *const MONTHS[LANGUAGE_COUNT][12] = {
    {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"},
    {"JAN", "FEB", "MAR", "APR", "MAI", "JUN", "JUL", "AUG", "SEP", "OKT", "NOV", "DES"},
};

void date_format(char *text, size_t size, Language language, int weekday, int day, int month) {
  snprintf(text, size, "%s %02d %s", WEEKDAYS[language][weekday], day, MONTHS[language][month]);
}
