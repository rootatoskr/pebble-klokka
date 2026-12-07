<!-- Uncomment when store/banner-720x320.png exists:
![<App Name>](store/banner-720x320.png)
-->

# <App Name>

<One or two sentences: what the app does and for whom.> Written for the Pebble Time 2 (emery).

<!-- Uncomment after publishing:
**[Get it in the Pebble appstore](<store URL>)**
-->

Current version: 1.0.0, history in [CHANGELOG.md](CHANGELOG.md).

## Features

- <What the user can do, one item per feature.>

## Buttons

- Up/Down: <action>.
- Select: <action>.
- Back: return to the watchface.

## Settings

<What the settings page in the Pebble app on the phone offers. Remove this section if there is no page.>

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
- `src/c/windows/main_window.c` - the main screen
- `src/c/modules/` - modules; `*_core.c` do not depend on the Pebble SDK
- `src/pkjs/index.js` - the phone code
- `tests/` - host tests: C for the watch modules, Node.js for the phone code
- `store/` - the appstore banner, icons, screenshots, description and release notes; appears with the first release
- `local/` - working files, not in the repository

## License

MIT, see [LICENSE](LICENSE).
