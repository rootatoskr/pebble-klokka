#pragma once

#include <stddef.h>

#include "language_core.h"

#define DATE_SIZE 16

// "SUN 06 DEC" or "SØN 06 DES". ``weekday`` is 0-6 from Sunday, ``day`` 1-31, ``month`` 0-11, as
// in ``struct tm``.
void date_format(char *text, size_t size, Language language, int weekday, int day, int month);
