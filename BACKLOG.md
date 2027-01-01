# Backlog

## Done

- [2027-01-01] 1.7.2 checked on the watch and live on the store. Departure board is now the first screenshot of the listing.
- [2027-01-01] Published 1.7.2: the Weather station sunrise and sunset row shows the icon, time and time left, with the dots as a style.
- [2026-12-28] Published 1.7.1: a picked city is kept, with its name on the date row, when the source is Same as the Weather app.
- [2026-12-28] Published 1.7.0: clearer digits with an accent dot, three hours on the Departure board (now the default with the Airport board effect), battery saver animates only on shake, Same as the Weather app, new store GIFs and banner. The banner needs uploading on the dashboard.
- [2026-12-28] Published 1.6.0: distance, rain, UV, air quality, wind (arrow for direction) and gust rows, three weather readings side by side, Timeline Quick View, a disconnect sign, a sunset symbol and light between set times. Live description updated.
- [2026-12-27] The repo and the appstore listing are public, with a README, and askmira.es links to both. Built and released up to 1.5.0 over 2026-12-26 and 27.

## Pending

- Match the new listing order (Departure board, Classic, Sun path, Weather station, Ramp) in `docs/store/listing.md`, the README image row and the layout list in the description, before the next `--replace-screenshots` publish.
- Real-watch check of 1.6.0: air quality permission, settings page, disconnect sign, Quick View, set times, distance in kilometres.
- Store screenshots: none shows the three weather readings yet (the listing already holds five).
- Real-watch check of 1.4.0: light mode colours, Departure board and Weather station, separator lines, sky colours, row styles, digit legibility and small text.
- Real-watch check of behaviour: shake sensitivity, the 3 second backlight, clock effect speed and feel, battery, permission prompts. Then pick the default effect.
- Battery changes, released in 1.5.0 without a watch check: check shake feel with one-second sensor batches, the backlight on the system timeout, rest during sleep, pause under a notification, Still below 20% and the weather request after a restart.
- Check whether the fog lines still cover the arc in Sun path.
- Rewrite `docs/DESIGN-RULES.md` around a few pass or fail checks without point scores, or drop it.

## Notes

- `pebble publish` has no `--vnc`: publish with `--no-gif-all-platforms --screenshots docs/store/emery_*.gif --replace-screenshots` (five files, in listing order) to keep the emulator window closed.
- Five layouts, all read as one device screen. A four large rows layout, an all-dots version of it and a whole-screen dot matrix were drawn and turned down. Unlit dots are never shown dimmed.
- `pebble publish --pbw build/aura-pixel.pbw --non-interactive --is-published` adds a release to the listing. It needs a new version number each time. `pebble app-update --description` changes the description (pebble-tool 5.5.0 and later); the banner is dashboard only.
- The settings preview (`src/pkjs/clay-custom.js`) is a JavaScript copy of the drawing code in `src/c/aura-pixel.c`. Change both together.
- `wscript` raises the number in `src/pkjs/build.js` on every build, and the settings page shows it.
- The clock effects and the preview have not been tried on a real watch or phone. Battery saver has only run in the emulator.
