# Aura Pixel

A pixel-type weather watchface for Pebble Time 2: a dot-matrix clock on a face laid out like a single device screen, with pixel weather art, up to three hours of forecast, and light and dark modes. Free, with no ads and no accounts.

**[Get it on the Pebble appstore](https://apps.repebble.com/4c4b07c8567d44b5b10c822f)**

![Sun path layout](docs/store/emery_sun-path.png) ![Classic layout](docs/store/emery_classic.png) ![Weather station layout](docs/store/emery_station.png) ![Departure board layout](docs/store/emery_board.png) ![Ramp layout](docs/store/emery_ramp.png)

## Layouts

- **Classic:** the clock, then pixel weather art on a sky colour beside now and the next hours, and one optional bottom row.
- **Sun path:** the sun (or the moon) crosses an arc from sunrise to sunset over the sky, then the clock and up to three forecast columns.
- **Ramp:** the clock first, then now and the next hours as bars whose height and colour follow the temperature.
- **Departure board:** the clock, then now and the next hours as the rows of a timetable.
- **Weather station:** the current weather, the clock, the next hours in columns and a line of dots between sunrise and sunset.

With the Aura scheme the sky in Classic and Sun path takes one colour for the weather and the hour, with stars, rain or snow. The date row shows the city the weather is for, from your settings or from the Weather app; with phone location it shows the month instead.

## Settings

- **Layout:** Departure board (the default), Sun path, Classic, Ramp or Weather station.
- **Mode:** automatic (dark after sunset), always light or always dark.
- **Separator lines:** shown, or hidden.
- **Weather station icon:** plain, or on the sky colour as in Classic (other schemes use their panel colour). Off by default.
- **Date row:** shown, or hidden to give its space to the clock and the weather.
- **Bead dots:** bolder dots that touch sideways, in the clock, the Classic weather art and the Ramp bars.
- **Colour scheme:** Aura (temperature ramp), Christmas, Ocean, Sunset, Neon or Mono, each with a light and a dark version, plus an accent override in ten colours. On Aura the default accent takes the current temperature's colour.
- **Animation:** Still redraws only on a new minute or new weather. Battery saver changes the minutes as Still does and plays the whole face only when you shake the watch (and when the face opens). Animated plays for about 2.5 seconds on each new minute and on a shake: the digits that change play the clock effect, the date row comes in from the left and the rows from the right, the forecast arrives one item at a time and the weather art moves.
- **Clock effect:** Assemble (dots fly together), Drop (dots fall into place), Roll (the old digit rolls up and out), Wipe (a bar uncovers the new time), Airport board (the default: each digit's dots blink at random until they settle on the time) or Mix (a different one each minute).
- **Forecast hours:** 1, 2 or 3.
- **Bottom row:** sunrise or sunset, steps, distance walked, battery, heart rate, chance of rain, UV index, air quality, wind, wind gusts, three of those weather readings side by side, or off, which gives the rest more room (a taller arc without the sun times in Sun path, taller bars in Ramp).
- **Bottom row style:** an icon and the value, centred, or an icon, a line of dots and the value. The dots run to your daily step goal (10,000 unless you change it), a full battery, from 40 to 180 beats a minute, or through the day or night up to the next sunrise or sunset.
- **Weather rows:** the chance of rain is the highest of this hour and the next two, UV is this hour's index, air quality is the European index, and wind and gusts are at 10 m, in km/h, mph or m/s. Wind's symbol is an arrow pointing where the wind blows. The symbol and dots take their colour from Aura's scales.
- **Three weather readings:** any three of rain, UV, air quality, wind and gusts, each as a symbol and a value. In Sun path they take the place of the forecast hours. Distance shows in kilometres or miles as the watch is set, and its dots run to your step goal at 0.75 m a step.

- **Weather:** Celsius or Fahrenheit, phone location or a city typed in the search box.

12 or 24 hour time follows the watch setting. The settings page folds into Look, Content, Motion, Weather and Credits, and only shows what applies to your current choices.

The settings page has a live preview of the face with sample weather, which follows every option. Tap it to see the animation.

## Quick View and the phone

While a timeline Quick View peek covers the bottom of the screen, the face draws what fits above it: the bottom row or the hourly columns give way, and Classic and Departure board show fewer forecast hours. A red Bluetooth sign appears in the top right corner while the watch has no connection to the phone.

## Shake

Shaking the watch lights the screen and, unless the animation is set to Still, plays it. The light follows the watch's own backlight setting and timeout. The face reads the motion sensor once a second to detect a shake, so it can take up to a second to react. Turning the option off in the settings stops the sensor altogether.

## Battery

The face redraws once a minute when still. The animation stops while a notification covers the face, while you sleep and below 20% battery, and shake detection stops in the first two cases too. Sleep detection needs the Health permission.

## Same as the Weather app

In the weather settings, Source can be set to Same as the Weather app: the temperature, sky and forecast then come from the weather provider set on the watch (such as [Aura AEMET](https://apps.repebble.com/bd45eabbb9874367905eaed4)) for your first weather location. Open-Meteo is asked about that same place for what the provider does not have. If the provider has nothing for it, Open-Meteo is used with the face's own location. If that first location is your current position and you have picked a city in the settings, the city wins and Open-Meteo is used.

## Privacy

Weather comes from [Open-Meteo](https://open-meteo.com), which receives the coordinates of the phone, of the chosen city or of your first Weather app location, rounded to two decimals (about 1 km), for the forecast and, if the bottom row shows it, the air quality. The city search sends the typed text to the Open-Meteo geocoder. Steps and heart rate stay on the watch. Needs Pebble mobile app 2.0.0 or newer.

## Design origin

The pixel-type layout is inspired by [Retro Face](https://apps.repebble.com/ba0b958dcd9f47c9a5292f69) by Limmat Studios. This is an independent implementation with its own code, font bitmaps and weather art, not affiliated with or endorsed by Limmat Studios.

## Build

Needs [pebble-tool](https://developer.repebble.com/sdk/) with SDK 4.44. The face is written in C, with PebbleKit JS and Clay for the weather and the settings, and targets the Pebble Time 2 (emery) only.

```bash
npm install
pebble build
pebble install --emulator emery
```

`src/pkjs/clay-custom.js` draws the settings preview with a JavaScript copy of the drawing code in `src/c/aura-pixel.c`, so a change to one needs the same change in the other.

## Credits and licence

Weather data by [Open-Meteo.com](https://open-meteo.com), licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Air quality from the Copernicus Atmosphere Monitoring Service (CAMS), through Open-Meteo. The code, font bitmaps and weather art are released under the [MIT licence](LICENSE).
