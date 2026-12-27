# Aura Pixel

A pixel-type weather watchface for Pebble Time 2: a double-size date and week row, a dot-matrix clock, pixel weather art, up to three hours of forecast and one optional bottom row.

## Layouts

- **Classic:** date and week, clock, pixel weather art beside the hourly forecast, and one optional bottom row.
- **Sun path:** the sun (or the moon) crosses an arc from sunrise to sunset over a sky with the current weather, then the clock and up to three forecast columns.
- **Ramp:** the clock first, then now and the next hours as bars whose height and colour follow the temperature.

With the Aura scheme the sky in Sun path follows the sun: day, twilight and night. There, steps, battery or heart rate take the place of the third forecast column.

## Settings

- **Layout:** Sun path (the default), Ramp or Classic.
- **Date row:** shown, or hidden to give its space to the clock and the weather.
- **Date and sunset row size:** Standard, Tall or Big. Tall and Big leave out the time left until sunrise or sunset; Big also leaves out the week number and shows an arrow for the word.
- **Bead dots:** bolder dots that touch sideways, in the clock, the Classic weather art and the Ramp bars.
- **Colour scheme:** Aura (temperature ramp), Christmas, Ocean, Sunset, Neon, Mono or Paper (light), plus an accent override in ten colours. On Aura the default accent takes the current temperature's colour.
- **Animation:** Still redraws only on a new minute or new weather. Battery saver plays the clock effect on the digits that change and leaves the rest of the screen at rest, for about 1 second (2 with Airport board); a shake plays it all. Animated plays for about 2.5 seconds on each new minute and on a shake: the digits that change play the clock effect, the date row comes in from the left and the bottom row from the right, the forecast arrives one item at a time and the weather art moves.
- **Clock effect:** Assemble (dots fly together), Drop (dots fall into place), Roll (the old digit rolls up and out), Wipe (a bar uncovers the new time), Airport board (each digit's dots blink at random until they settle on the time) or Mix (a different one each minute).
- **Week number:** shown with the date, or hidden.
- **Forecast hours:** 1, 2 or 3.
- **Bottom row:** sunrise or sunset, steps, battery, heart rate, or off, which gives the rest more room (a taller arc without the sun times in Sun path, taller bars in Ramp).
- **Weather:** Celsius or Fahrenheit, phone location or a city typed in the search box.

12 or 24 hour time follows the watch setting.

The settings page has a live preview of the face with sample weather, which follows every option. Tap it to see the animation.

## Shake

Shaking the watch lights the screen for 3 seconds and, in Animated mode, plays the animation. The face reads the motion sensor continuously to detect it, which costs some battery.

## Privacy

Weather comes from [Open-Meteo](https://open-meteo.com), which receives the coordinates of the phone or of the chosen city, rounded to two decimals (about 1 km). The city search sends the typed text to the Open-Meteo geocoder. Steps and heart rate stay on the watch. Needs Pebble mobile app 2.0.0 or newer.

## Design origin

The pixel-type layout is inspired by [Retro Face](https://apps.repebble.com/ba0b958dcd9f47c9a5292f69) by Limmat Studios. This is an independent implementation with its own code, font bitmaps and weather art, not affiliated with or endorsed by Limmat Studios.
