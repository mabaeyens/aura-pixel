# Backlog

## Done

- [2027-01-01] Published 1.7.2: the Weather station sunrise and sunset row shows the icon, time and time left, with the dots as a style.
- [2026-12-28] Published 1.7.1: a picked city is kept, with its name on the date row, when the source is Same as the Weather app.
- [2026-12-28] Published 1.7.0: clearer digits with an accent dot, three hours on the Departure board (now the default with the Airport board effect), battery saver animates only on shake, Same as the Weather app, new store GIFs and banner. The banner needs uploading on the dashboard.
- [2026-12-28] Published 1.6.0: distance, rain, UV, air quality, wind (arrow for direction) and gust rows, three weather readings side by side, Timeline Quick View, a disconnect sign, a sunset symbol and light between set times. Live description updated.
- [2026-12-27] Published 1.5.0: shake sensor read once a second with an off setting, rest during sleep, under notifications and below 20% battery, system backlight timeout, fewer weather fetches. The dashboard description still needs the new shake wording pasted by hand.
- [2026-12-27] The repo is public, with a README covering the store link, screenshots, build and credits. Linked from the aura-pebble README and askmira.es.
- [2026-12-27] The appstore listing is public. askmira.es links to it.
- [2026-12-27] 1.4.0 uploaded: row styles, daily step goal, sky colour behind the Weather station icon, folding settings page, new screenshots.

- [2026-12-27] 1.3.0 uploaded to the Hidden listing with five Airport board GIFs, the new description and the new banner; still hidden. Every layout redrawn as a single device screen, with two new ones (Departure board and Weather station), light and dark modes, a separator lines setting and a flat sky colour that follows the weather. Week number and row size settings removed.
- [2026-12-27] Sun path with the bottom row off hides the sun times and gives their room to a taller arc (build 26, not uploaded). askmira.es shows the three layouts.
- [2026-12-26] 1.2.0 uploaded to the Hidden listing with three new GIFs; still hidden. Banner redrawn for three layouts. After that upload, Bead dots also covers the Classic weather art and the Ramp bars (build 25, not uploaded).
- [2026-12-26] Three layouts (Classic, Sun path, Ramp); Sky and Stack removed, saved settings fall back to Sun path. New row size setting (Standard, Tall, Big) and Bead dots toggle. Sunrise or sunset with the time left, coloured temperatures, review fixes. Not uploaded to the store.
- [2026-12-26] 1.1.1 uploaded to the Hidden listing with the two-decimal rounding, new banner in place. Listed on askmira.es as Coming soon.
- [2026-12-26] The phone's position is rounded to two decimals before it goes to Open-Meteo, still as 1.1.0.
- [2026-12-26] Sun path is the default layout. New Battery saver animation option: only the digits that change move on a new minute. Store banner (Sun path and Sky), GIFs and screenshots redrawn with the current look; store credit line shortened.
- [2026-12-26] Ramp bars keep the temperature colours in every scheme but Mono. Paper: deep blue art panel, yellow art sun, lighter grey icon clouds. Small icons stay solid (dotted ones do not read at 2 px).
- 2026-12-26 Redrew the weather art as big round dots like the clock, with filled icons. Gave a single forecast hour its own block in every layout, lined up Stack, and let the Sky temperature grow without the bottom row.
- 2026-12-26 Design pass after an adversarial review: finer temperature ramp with a matching default accent, heavier round digits, dithered sky, dot bars in Ramp, overlap and no-data fixes. Flip dots and Split flap became one Airport board effect.
- 2026-12-26 Created the store listing as Hidden, with the earlier banner and GIFs.
- 2026-12-26 Added clock effects (including Flip dots and Split flap), a live preview on the settings page, a build number, store screenshots and the listing banner. Wrote the store listing text.
- 2026-12-26 Built 1.0.0. Passed an emulator run and a settings page check.
- 2026-12-26 Added the Sun path, Sky, Ramp and Stack layouts beside Classic, with date row, bottom row and weather side options.

## Pending

- Real-watch check of 1.7.2: the Weather station sunrise and sunset row in both styles. Also confirm the live listing shows 1.7.2 and the new station GIF.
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
