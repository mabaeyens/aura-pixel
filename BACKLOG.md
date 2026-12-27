# Backlog

## Blocked on

- **Publishing is on hold.** No Pebble appstore release and no public repo until further notice. The message to the Retro Face developer (Limmat Studios) was sent on 2026-12-26; if they ask to see the code, add them to this repo.

## Done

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

- Real-watch check of 1.3.0: light mode colours, Departure board and Weather station, separator lines, sky colours, digit legibility and small text.
- Real-watch check of behaviour: shake sensitivity, the 3 second backlight, clock effect speed and feel, battery, permission prompts. Then pick the default effect.
- Check whether the fog lines still cover the arc in Sun path.
- askmira.es still shows the three-layout version: refresh it with the new screenshots.
- Decide whether to make the listing public, after giving Limmat time to reply. Then replace Coming soon on askmira.es with the store link.
- `docs/DESIGN-RULES.md` is untracked: rewrite it around a few pass or fail checks without point scores, or drop it.

## Notes

- Five layouts, all read as one device screen. A four large rows layout, an all-dots version of it and a whole-screen dot matrix were drawn and turned down. Unlit dots are never shown dimmed.
- `pebble publish --pbw build/aura-pixel.pbw --non-interactive` adds a release to the existing Hidden listing and leaves it hidden. It needs a new version number each time. `pebble app-update --description` changes the description (pebble-tool 5.5.0 and later); the banner is dashboard only. Only the new-app path forces a listing public, so check that the listing id resolves first and check visibility after.
- The settings preview (`src/pkjs/clay-custom.js`) is a JavaScript copy of the drawing code in `src/c/aura-pixel.c`. Change both together.
- `wscript` raises the number in `src/pkjs/build.js` on every build, and the settings page shows it.
- The clock effects and the preview have not been tried on a real watch or phone. Battery saver has only run in the emulator.
