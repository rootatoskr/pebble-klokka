#include <stdio.h>
#include <string.h>

#include "runner.h"
#include "words_core.h"

#define DAY 1440
#define MAX_HOUR_CHARS 12
#define MAX_MINUTE_CHARS 10

static int prv_chars(const char *text) {
  int count = 0;
  for (; *text; text++) {
    count += ((unsigned char)*text & 0xC0) != 0x80;
  }
  return count;
}

static int prv_is(Language language, bool is_24h, int hour, int minute, const char *expected) {
  Words words;
  char text[64];
  words_from_time(&words, language, is_24h, hour, minute);
  snprintf(text, sizeof(text), "%s/%s/%s", words.hour, words.minutes[0], words.minutes[1]);
  if (strcmp(text, expected) != 0) {
    printf("got %s, expected %s\n", text, expected);
    return 0;
  }
  return 1;
}

static void test_english(void) {
  CHECK(prv_is(LANGUAGE_ENGLISH, false, 10, 41, "ten/forty/one"));
  CHECK(prv_is(LANGUAGE_ENGLISH, false, 12, 35, "twelve/thirty/five"));
  CHECK(prv_is(LANGUAGE_ENGLISH, false, 10, 0, "ten/o'clock/"));
  CHECK(prv_is(LANGUAGE_ENGLISH, true, 13, 0, "thirteen/hundred/"));
  CHECK(prv_is(LANGUAGE_ENGLISH, false, 13, 0, "one/o'clock/"));
  CHECK(prv_is(LANGUAGE_ENGLISH, false, 10, 5, "ten/oh five/"));
  CHECK(prv_is(LANGUAGE_ENGLISH, true, 0, 7, "zero/oh seven/"));
  CHECK(prv_is(LANGUAGE_ENGLISH, false, 0, 7, "twelve/oh seven/"));
  CHECK(prv_is(LANGUAGE_ENGLISH, true, 0, 0, "zero/hundred/"));
  CHECK(prv_is(LANGUAGE_ENGLISH, true, 23, 47, "twenty three/forty/seven"));
  CHECK(prv_is(LANGUAGE_ENGLISH, true, 20, 20, "twenty/twenty/"));
}

static void test_norwegian(void) {
  CHECK(prv_is(LANGUAGE_NORWEGIAN, false, 10, 41, "ti/førtien/"));
  CHECK(prv_is(LANGUAGE_NORWEGIAN, false, 12, 35, "tolv/trettifem/"));
  CHECK(prv_is(LANGUAGE_NORWEGIAN, true, 0, 7, "tolv/sju/"));
  CHECK(prv_is(LANGUAGE_NORWEGIAN, false, 0, 7, "tolv/sju/"));
  CHECK(prv_is(LANGUAGE_NORWEGIAN, false, 13, 27, "ett/tjuesju/"));
  CHECK(prv_is(LANGUAGE_NORWEGIAN, true, 1, 1, "ett/en/"));
  CHECK(prv_is(LANGUAGE_NORWEGIAN, true, 21, 32, "tjueen/trettito/"));
  CHECK(prv_is(LANGUAGE_NORWEGIAN, true, 23, 47, "tjuetre/førtisju/"));
  CHECK(prv_is(LANGUAGE_NORWEGIAN, true, 20, 58, "tjue/femtiåtte/"));
  for (int is_24h = 0; is_24h < 2; is_24h++) {
    CHECK(prv_is(LANGUAGE_NORWEGIAN, is_24h, 10, 0, "ti//"));
    CHECK(prv_is(LANGUAGE_NORWEGIAN, is_24h, 10, 5, "ti/fem/"));
    CHECK(prv_is(LANGUAGE_NORWEGIAN, is_24h, 13, 0, is_24h ? "tretten//" : "ett//"));
    CHECK(prv_is(LANGUAGE_NORWEGIAN, is_24h, 0, 0, "tolv//"));
    CHECK(prv_is(LANGUAGE_NORWEGIAN, is_24h, 0, 15, "tolv/femten/"));
    CHECK(prv_is(LANGUAGE_NORWEGIAN, is_24h, 1, 0, "ett//"));
  }
}

// The same characters as in ``characterRegex`` of the fonts in package.json.
#define BOLD_44_CHARS "aefghijklmnorstuvwxyzå"
#define BOLD_36_CHARS " ehnortwy"
#define REGULAR_42_CHARS "' acdefghijklmnorstuvwxyåø"

static int prv_in_font(const char *text, const char *font_chars) {
  while (*text) {
    char letter[3] = {text[0], '\0', '\0'};
    if ((unsigned char)text[0] >= 0x80) {
      letter[1] = text[1];
    }
    if (strstr(font_chars, letter) == NULL) {
      return 0;
    }
    text += strlen(letter);
  }
  return 1;
}

// Every minute of the day in both languages and formats: lines in range, only characters that are
// in the font, and no two different times with the same words, except that in Norwegian midnight's
// hour is the same as noon's.
static void test_every_minute(void) {
  static Words day[DAY];
  int minutes_checked = 0;
  for (int language = 0; language < LANGUAGE_COUNT; language++) {
    for (int is_24h = 0; is_24h < 2; is_24h++) {
      for (int t = 0; t < DAY; t++) {
        Words *words = &day[t];
        words_from_time(words, (Language)language, is_24h, t / 60, t % 60);
        const char *lines[] = {words->hour, words->minutes[0], words->minutes[1]};
        CHECK(prv_chars(lines[0]) >= 2 && prv_chars(lines[0]) <= MAX_HOUR_CHARS);
        bool no_minutes = language == LANGUAGE_NORWEGIAN && t % 60 == 0;
        CHECK(no_minutes ? *lines[1] == '\0' : prv_chars(lines[1]) >= 2);
        CHECK(prv_chars(lines[1]) <= MAX_MINUTE_CHARS);
        CHECK(language == LANGUAGE_ENGLISH || *lines[2] == '\0');
        for (int i = 0; i < 3; i++) {
          CHECK(strstr(lines[i], "null") == NULL);
        }
        CHECK(prv_chars(lines[2]) <= MAX_MINUTE_CHARS);
        CHECK(words->long_hour == (strchr(words->hour, ' ') != NULL));
        CHECK(words->long_hour == (language == LANGUAGE_ENGLISH && is_24h && t / 60 > 20));
        CHECK(prv_in_font(lines[0], words->long_hour ? BOLD_36_CHARS : BOLD_44_CHARS));
        CHECK(prv_in_font(lines[1], REGULAR_42_CHARS));
        CHECK(prv_in_font(lines[2], REGULAR_42_CHARS));
        minutes_checked++;
      }
      int period = is_24h ? DAY : DAY / 2;
      for (int a = 0; a < DAY; a++) {
        for (int b = a + 1; b < DAY; b++) {
          int same = strcmp(day[a].hour, day[b].hour) == 0 && strcmp(day[a].minutes[0], day[b].minutes[0]) == 0 &&
                     strcmp(day[a].minutes[1], day[b].minutes[1]) == 0;
          bool midnight = language == LANGUAGE_NORWEGIAN && a < 60 && b - a == DAY / 2;
          if (same != ((b - a) % period == 0 || midnight)) {
            CHECK(!"different times must differ in words");
          }
        }
      }
    }
  }
  CHECK(minutes_checked == DAY * 4);
  printf("%d minutes checked (%d x 2 languages x 2 formats)\n", minutes_checked, DAY);
}

void run_words_core_tests(void) {
  RUN(test_english);
  RUN(test_norwegian);
  RUN(test_every_minute);
}
