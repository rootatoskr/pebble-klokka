#pragma once

#include <stddef.h>

#include "language_core.h"

#define DATE_SIZE 20

// "SUN 6 DEC" or "SØN 6. DES"; with a week number, "SUN 6 DEC W49" or "SØN 6. DES U49".
// ``weekday`` is 0-6 from Sunday, ``day`` 1-31, ``month`` 0-11, as in ``struct tm``; ``week`` is 0
// to leave it out.
void date_format(char *text, size_t size, Language language, int weekday, int day, int month, int week);
