# Backlog

## Blocked on

- **Publishing is on hold.** No Pebble appstore release and no public repo until further notice. The message to the Retro Face developer (Limmat Studios) was sent on 2026-12-26; if they ask to see the code, add them to this repo.

## Done

- 2026-12-26 Added clock effects (including Flip dots and Split flap), a live preview on the settings page, a build number, store screenshots and the listing banner. Wrote the store listing text.
- 2026-12-26 Built 1.0.0. Passed an emulator run and a settings page check.
- 2026-12-26 Added the Sun path, Sky, Ramp and Stack layouts beside Classic, with date row, bottom row and weather side options.

## Pending

- Real-watch check: shake sensitivity, the 3 second backlight, animation feel and battery, permission prompts, small text.
- Real-watch check of the five layouts and their toggles.
- Real-watch check of the clock effects and their speed, then pick the default.
- Redo the animated store screenshots once the default clock effect is picked.
- Upload the listing (text in `docs/store/listing.md`) when the hold lifts, choosing Listed, Unlisted or Hidden. Decide whether the Retro Face credit line stays in the description.

## Notes

- Never run `pebble publish` for this face while the hold stands: it sends `visible` and `isPublished` as true whatever the flags say, and it cannot upload a banner. Use the web dashboard. Not checked: whether the dashboard offers Hidden before the first submit.
- The settings preview (`src/pkjs/clay-custom.js`) is a JavaScript copy of the drawing code in `src/c/aura-pixel.c`. Change both together.
- `wscript` raises the number in `src/pkjs/build.js` on every build, and the settings page shows it.
- The clock effects and the preview have not been tried on a real watch or phone. Flip dots and Split flap have not run in the emulator either.
