# Backlog

## Blocked on

- **Publishing is on hold.** No Pebble appstore release and no public repo until further notice. The message to the Retro Face developer (Limmat Studios) was sent on 2026-12-26; if they ask to see the code, add them to this repo.

## Done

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

- Real-watch check: shake sensitivity, the 3 second backlight, animation feel and battery, permission prompts, small text.
- Real-watch check of the five layouts and their toggles.
- Real-watch check of the clock effects and their speed, then pick the default.
- Real-watch check of the new look: warm colours on the panel, the dithered sky, digit legibility, shading on Ramp bars and clouds.
- Check the daytime and dusk sky dithering on the watch.
- Upload the new banner and description (`docs/store/`) to the Hidden listing by hand (1.1.0 and the GIFs are up). Keep it Hidden until the hold lifts.

## Notes

- Never run `pebble publish` for this face while the hold stands: it sends `visible` and `isPublished` as true whatever the flags say, and it cannot upload a banner. Use the web dashboard. Not checked: whether the dashboard offers Hidden before the first submit.
- The settings preview (`src/pkjs/clay-custom.js`) is a JavaScript copy of the drawing code in `src/c/aura-pixel.c`. Change both together.
- `wscript` raises the number in `src/pkjs/build.js` on every build, and the settings page shows it.
- The clock effects and the preview have not been tried on a real watch or phone. Airport board has not run in the emulator either.
