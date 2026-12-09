<!-- Uncomment when store/banner-720x320.png exists:
![Klokka](store/banner-720x320.png)
-->

# Klokka

A watchface that tells the time in words, in English or Norwegian, with the date and no animations. Written for the Pebble Time 2 (emery).

Inspired by Pebble's Sliding Text.

Current version: 1.0.0, history in [CHANGELOG.md](CHANGELOG.md).

## Features

- Time in words: "ten forty one" or "ti førtien".
- 12-hour or 24-hour time, as set on the watch.
- Three styles: the date at the bottom, the date between the hour and the minutes, or the hour on a bar.
- The date: "SUN 6 DEC" or "SØN 6. DES", with the week number if you like.
- A mark when the phone disconnects.
- Makes room for Timeline Quick View.

## Settings

On the settings page in the Pebble app on the phone:

- Language: English or Norwegian (Bokmål).
- Style: Classic, Split or Banner.
- Theme: dark or light.
- Accent color of the bars: White (black in the light theme), Red, Green, Blue or Purple; darker in the light theme.
- Show the date: on or off.
- Show the week number (ISO 8601): on or off.
- When the phone disconnects: Off, Icon, Corner or Outline.

## Building

Requires the Pebble SDK and the `pebble` tool.

```sh
pebble build
pebble install --emulator emery
```

## Tests

C tests of the watch modules and Node.js tests of the phone code, no packages needed:

```sh
make -C tests
node --test tests/
```

## Project layout

- `src/c/main.c` - entry point
- `src/c/windows/main_window.c` - the screen
- `src/c/modules/` - modules; `*_core` do not depend on the Pebble SDK:
  - `language_core.h` - the list of languages
  - `words_core.c` - the time in words
  - `date_core.c` - the date line
  - `week_core.c` - the week number
  - `layout_core.c` - the positions of the lines and bars in every style
  - `color_core.c` - the accent colors and the text color on them
  - `mark_core.c` - the marks of a lost phone
  - `phone_link.c` - whether the phone is connected
  - `settings.c` - the settings: storage and messages from the phone
- `src/pkjs/` - the phone code:
  - `index.js` - entry point, messages to the watch
  - `settings_logic.js` - validation and storage of the settings
  - `config_page.js` - the settings page
- `resources/` - the fonts and their license, `BarlowSemiCondensed-OFL.txt`
- `tests/` - host tests: C for the watch modules (`test_words_core.c` and `test_layout_core.c` check every minute of the day, with the letter sizes from `font_ink.h`), Node.js for the phone code
- `store/` - the appstore screenshots, description and release notes
- `local/` - working files, not in the repository

## License

MIT, see [LICENSE](LICENSE). The Barlow Semi Condensed font (Bold and Regular) is under the SIL Open Font License, see [resources/BarlowSemiCondensed-OFL.txt](resources/BarlowSemiCondensed-OFL.txt).
