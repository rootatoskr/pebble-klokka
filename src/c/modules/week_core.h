#pragma once

// The ISO 8601 week number, 1-53. ``year`` is the full year; ``yday`` is 0-365 and ``weekday`` 0-6
// from Sunday, as in ``struct tm``.
int week_number(int year, int yday, int weekday);
