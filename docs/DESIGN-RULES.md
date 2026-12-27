# Design rules for a 200 x 228 watch face

Screen: about 202 ppi, roughly 25 x 29 mm, 64 colours, reflective LCD. At 35 cm a capital needs about 13 px to be acceptable and 16 to 18 px to be comfortable. The pixel thresholds and weights below are inferred from general legibility and design sources, not measured on this panel.

## Scoring sheet (100 points)

| Category | Weight | Passes when |
|---|---|---|
| Time glance | 22 | Time digits at least 40 px and twice the next element; readable in a half-second look |
| Secondary legibility | 15 | Values at least 13 px tall, labels 10 px, no meaningful 1 px line |
| Contrast | 13 | Small text strong against a flat background; checked on the watch |
| Hierarchy and load | 12 | At most 3 text sizes; about 6 things to read |
| Layout | 10 | One grid, equal left and right margins, more space between groups than inside them |
| Coherence | 10 | One dot logic, one font, one icon style, one separator style |
| Living delight | 8 | Something true changes with the weather or the hour |
| Colour meaning | 5 | One meaning per colour, few colours that are not data |
| Identity and craft | 5 | One recognisable idea; no stray or misaligned pixels |

Gates, any of which caps the score at 50: the time cannot be read at a flash, it cannot be read indoors without the backlight, or must-read text is under 10 px.

## Family scores (2026-12-27)

Scored from the current store screenshots (Pixel 1.5.0, Essential 1.8.1, LCD 1.10.2) by a reviewer that did not see the earlier scores. A few points of difference is a tie. Contrast on the panel, reading without the backlight and glance time still need the watch.

| Category | Pixel | Essential | LCD |
|---|---|---|---|
| Time glance (22) | 20 | 15 | 21 |
| Secondary legibility (15) | 13 | 14 | 9 |
| Contrast (13) | 10 | 8 | 11 |
| Hierarchy and load (12) | 7 | 11 | 6 |
| Layout (10) | 7 | 8 | 7 |
| Coherence (10) | 7 | 9 | 6 |
| Living delight (8) | 7 | 3 | 7 |
| Colour meaning (5) | 3 | 4 | 3 |
| Identity and craft (5) | 4 | 4 | 4 |
| **Total** | **78** | **76** | **74** |
| Earlier estimate | 69 (a mock) | 85 | 76 |

The earlier estimate used a different, less strict reading, so the change is not all design work.

No gate applies. LCD is the closest: its "SUNSET IN" and "NEXT 12H" captions are 9 px, which would cap it at 50 if they counted as must-read.

## What well-liked Pebble faces share

From 20 of the most hearted colour faces (old and recent): the time is the largest digit; text sits on a flat field or plate with art beside it; values have fixed places; each face has one idea that can be named; all are configurable. Density, palette size and decoration do not predict liking. Dataload is dense (about 25 items, tiny labels) but keeps a strict column grid, repeats one label-over-value cell, isolates the time and uses flat colour. It is read by looking things up, not at a glance. Hearts also reflect age and promotion, so they are not a readability measure.

## What the most used faces share

This is the measure that matters to me: what stays on the wrist, more than what gets hearts. Source: the store's Most Used list, "since Oct 2025", top 30, read on 2026-12-26. The store does not explain how it measures use, and the reasons below are read from screenshots.

- The time is the largest thing on all 30.
- 26 of 30 show weather.
- All 30 can be configured.
- 25 of 30 have negligible or small battery impact, 5 have large.
- No single style wins: plain big digits, instrument and homage faces, weather pictures and graphs, and data grids are all in the top 10 or close to it.
- Density is not a barrier: Dataload is 4th.
- Hearts and use differ: Halcyon (1,074 hearts) is 3rd, Real Weather (16,137) is 27th, and YWeather, the most hearted, is not in the top 30.

Reading of it: a face stays when the time is instant, what else it shows is wanted every day, each value is always in the same place, and it can be made one's own. The picture or style is why it gets picked; it is not enough to keep it. For scoring, the six-item guide is about reading order, not a hard cap: more is fine on a strict grid below the time.

## House rules for Pixel

1. **Two grains only:** round dots for the time and pictures, one square pixel font for words and numbers. No smooth discs, curves or a third dot size.
2. **Three text sizes:** the time, one size for temperatures, one size for words.
3. **One margin:** the same on the left and right of every row, on every layout. Today the header uses 6 px on the left and 4 px on the right.
4. **Flat behind text:** no dithering under or inside text. Depth comes from flat bands of neighbouring colours.
5. **Colour means temperature.** Words and the time stay neutral. Sun yellow and water blue live inside the art only.
6. **Same words as the family:** one wording for sunset and sunrise, shared with LCD.
7. **One header** on every layout.
8. **One focal gesture:** the dot picture that carries the weather. Anything that competes with it goes.

## Depth and texture

Works: flat stepped bands at least 12 px tall, a hard 2 px offset shadow on large shapes over light or mid backgrounds, two-tone shading on art 24 px or larger, sparse stars or rain kept clear of text.

Does not work: soft shadows and glows, 1 px shadows, shadows on black, dithering under text, checker patterns between far-apart colours, gradients over the whole screen. Apple Watch gets its smoothness from millions of colours and antialiasing, neither of which is available here.

## What keeps a face loved

No study measures long-term attachment to a watch face. The nearest evidence suggests a calm skeleton that never changes, a slow layer that changes for a true reason, one or two small things noticed after days, and personal choices (place, colours).

## Sources

- Pebble design guide: https://developer.repebble.com/guides/design-and-interaction/recommended.md
- Apple HIG, complications and accessibility: https://developer.apple.com/design/human-interface-guidelines/complications.md
- Wear OS watch faces: https://developer.android.com/design/ui/wear/guides/m2-5/surfaces/watch-faces
- Glanceable visualisation on smartwatches: https://www.microsoft.com/en-us/research/uploads/prod/2018/08/GlanceableVis-InfoVis2018.pdf
- Contrast: https://www.w3.org/WAI/WCAG22/Understanding/contrast-minimum.html
- Visual hierarchy: https://www.nngroup.com/articles/principles-visual-design/
- Pixel art technique: https://www.androidarts.com/pixtut/pixelart.htm
- Dataload: https://apps.repebble.com/dataload_0c9cf98785e743a8a17ce539
