# Aura Pixel

A pixel-type weather watchface for Pebble Time 2: a double-size date and week row, a dot-matrix clock, pixel weather art, up to three hours of forecast and one optional bottom row.

## Layouts

- **Classic:** date and week, clock, pixel weather art beside the hourly forecast, and one optional bottom row.
- **Sun path:** the sun (or the moon) crosses an arc from sunrise to sunset over a sky with the current weather, then the clock and up to three forecast columns.
- **Sky:** a full-width sky with a large temperature, the next sunrise or sunset and the weather art, then the clock and up to three forecast columns.
- **Ramp:** the clock first, then now and the next hours as bars whose height and colour follow the temperature.
- **Stack:** hours over minutes, with a weather column on the right or the left.

With the Aura scheme the sky in Sun path and Sky follows the sun: day, twilight and night. In those two, steps, battery or heart rate take the place of the third forecast column.

## Settings

- **Layout:** Classic, Sun path, Sky, Ramp or Stack.
- **Date row:** in every layout but Ramp, shown, or hidden to give its space to the clock and the weather.
- **Weather side:** in Stack, right or left.
- **Colour scheme:** Aura (temperature ramp), Christmas, Ocean, Sunset, Neon, Mono or Paper (light), plus an accent override in ten colours.
- **Animation:** Still redraws only on a new minute or new weather. Animated plays for about 2.5 seconds on each new minute and on a shake: the digits assemble from pixels, the date and bottom rows scroll in and the weather art moves.
- **Week number:** shown with the date, or hidden.
- **Forecast hours:** 1, 2 or 3.
- **Bottom row:** sunrise or sunset, steps, battery, heart rate, or off, which gives the rest more room (taller bars in Ramp).
- **Weather:** Celsius or Fahrenheit, phone location or a city typed in the search box.

12 or 24 hour time follows the watch setting.

## Shake

Shaking the watch lights the screen for 3 seconds and, in Animated mode, plays the animation. The face reads the motion sensor continuously to detect it, which costs some battery.

## Privacy

Weather comes from [Open-Meteo](https://open-meteo.com), which receives the coordinates of the phone or of the chosen city. The city search sends the typed text to the Open-Meteo geocoder. Steps and heart rate stay on the watch. Needs Pebble mobile app 2.0.0 or newer.

## Design origin

The pixel-type layout is inspired by [Retro Face](https://apps.repebble.com/ba0b958dcd9f47c9a5292f69) by Limmat Studios. This is an independent implementation with its own code, font bitmaps and weather art, not affiliated with or endorsed by Limmat Studios.
