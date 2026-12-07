# Klokka

A watchface that tells the time in words, in English or Norwegian, with the date and no animations. Written for the Pebble Time 2 (emery).

Inspired by Pebble's Sliding Text.

Current version: 1.0.0, history in [CHANGELOG.md](CHANGELOG.md).

## Features

- Time in words: "ten forty one" or "ti førtien".
- 12-hour or 24-hour time, as set on the watch.
- The date at the bottom: "SUN 06 DEC" or "SØN 06 DES".
- Makes room for Timeline Quick View.

## Settings

On the settings page in the Pebble app on the phone:

- Language: English or Norwegian (Bokmål).
- Theme: dark or light.
- Show the date: on or off.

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
- `src/c/modules/` - modules; `*_core.c` do not depend on the Pebble SDK
- `src/pkjs/` - the phone code and the settings page
- `resources/` - the fonts
- `tests/` - host tests: C for the watch modules, Node.js for the phone code
- `local/` - working files, not in the repository

## License

MIT, see [LICENSE](LICENSE). The Barlow Semi Condensed font is under the SIL Open Font License, see [resources/BarlowSemiCondensed-OFL.txt](resources/BarlowSemiCondensed-OFL.txt).
