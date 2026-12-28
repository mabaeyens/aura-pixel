var pkg = require('../../package.json');

// Values are indexes into the tables in src/c/aura-pixel.c.
var THEMES = [
  { "label": "Aura", "value": "0" },
  { "label": "Christmas", "value": "1" },
  { "label": "Ocean", "value": "2" },
  { "label": "Sunset", "value": "3" },
  { "label": "Neon", "value": "4" },
  { "label": "Mono", "value": "5" }
];

var ACCENTS = [{ "label": "Scheme default", "value": "-1" }].concat(
  ['Red', 'Orange', 'Amber', 'Lime', 'Green', 'Cyan', 'Blue', 'Violet', 'Magenta', 'Pink']
    .map(function (name, i) { return { "label": name, "value": String(i) }; }));

// The custom function in clay-custom.js folds the sections under their headings
// and hides the settings that do nothing with the current choices.
var READINGS = [{ "label": "Chance of rain", "value": "6" }, { "label": "UV index", "value": "7" }, { "label": "Air quality", "value": "8" },
  { "label": "Wind", "value": "9" }, { "label": "Wind gusts", "value": "10" }];

module.exports = [
  {
    "type": "section",
    "items": [
      { "type": "heading", "defaultValue": "Look" },
      { "type": "select", "messageKey": "LAYOUT", "label": "Layout", "defaultValue": "5",
        "options": [{ "label": "Classic", "value": "0" }, { "label": "Sun path", "value": "1" }, { "label": "Ramp", "value": "3" },
                    { "label": "Departure board", "value": "5" }, { "label": "Weather station", "value": "6" }] },
      { "type": "select", "messageKey": "MODE", "label": "Mode", "defaultValue": "0",
        "options": [{ "label": "Automatic (dark after sunset)", "value": "0" }, { "label": "Always light", "value": "1" }, { "label": "Always dark", "value": "2" }, { "label": "Light between set times", "value": "3" }] },
      { "type": "input", "messageKey": "LIGHT_FROM", "label": "Light from", "defaultValue": "06:00", "attributes": { "type": "time" } },
      { "type": "input", "messageKey": "DARK_FROM", "label": "Dark from", "defaultValue": "23:00", "attributes": { "type": "time" } },
      { "type": "select", "messageKey": "THEME", "label": "Colour scheme", "defaultValue": "0", "options": THEMES },
      { "type": "select", "messageKey": "ACCENT", "label": "Accent", "defaultValue": "-1", "options": ACCENTS },
      { "type": "toggle", "messageKey": "BEADS", "label": "Bead dots (bolder)", "defaultValue": false },
      { "type": "toggle", "messageKey": "LINES", "label": "Separator lines", "defaultValue": true },
      { "type": "toggle", "messageKey": "STATION_SKY", "label": "Colour behind the weather icon", "defaultValue": false }
    ]
  },
  {
    "type": "section",
    "items": [
      { "type": "heading", "defaultValue": "Content" },
      { "type": "toggle", "messageKey": "SHOW_DATE", "label": "Date row", "defaultValue": true },
      { "type": "select", "messageKey": "HOURS", "label": "Forecast hours", "defaultValue": "3",
        "options": [{ "label": "1", "value": "1" }, { "label": "2", "value": "2" }, { "label": "3", "value": "3" }] },
      { "type": "select", "messageKey": "ROW", "label": "Bottom row", "defaultValue": "1",
        "options": [
          { "label": "Off", "value": "0" },
          { "label": "Sunrise / sunset", "value": "1" },
          { "label": "Steps", "value": "2" },
          { "label": "Distance walked", "value": "5" },
          { "label": "Battery", "value": "3" },
          { "label": "Heart rate", "value": "4" },
          { "label": "Chance of rain", "value": "6" },
          { "label": "UV index", "value": "7" },
          { "label": "Air quality", "value": "8" },
          { "label": "Wind", "value": "9" },
          { "label": "Wind gusts", "value": "10" },
          { "label": "Three weather readings", "value": "11" }
        ] },
      { "type": "select", "messageKey": "SLOT1", "label": "Left", "defaultValue": "6", "options": READINGS },
      { "type": "select", "messageKey": "SLOT2", "label": "Middle", "defaultValue": "9", "options": READINGS },
      { "type": "select", "messageKey": "SLOT3", "label": "Right", "defaultValue": "7", "options": READINGS },
      { "type": "select", "messageKey": "WIND_UNIT", "label": "Wind in", "defaultValue": "0",
        "options": [{ "label": "km/h", "value": "0" }, { "label": "mph", "value": "1" }, { "label": "m/s", "value": "2" }] },
      { "type": "text", "id": "NOTE_SUN", "defaultValue": "In Sun path this takes the place of the third forecast hour." },
      { "type": "select", "messageKey": "ROW_STYLE", "label": "Show it as", "defaultValue": "0",
        "options": [{ "label": "Icon and value", "value": "0" }, { "label": "Icon, dots and value", "value": "1" }] },
      { "type": "input", "messageKey": "STEP_GOAL", "label": "Daily step goal", "defaultValue": "10000",
        "description": "Distance fills its dots at this goal, counting 0.75 m a step.",
        "attributes": { "type": "number", "placeholder": "10000" } }
    ]
  },
  {
    "type": "section",
    "items": [
      { "type": "heading", "defaultValue": "Motion" },
      { "type": "select", "messageKey": "ANIMATE", "label": "Animation", "defaultValue": "1",
        "options": [{ "label": "Still", "value": "0" }, { "label": "Battery saver", "value": "2" }, { "label": "Animated", "value": "1" }] },
      { "type": "select", "messageKey": "CLOCK_FX", "label": "Clock effect", "defaultValue": "5",
        "options": [{ "label": "Assemble", "value": "0" }, { "label": "Drop", "value": "1" }, { "label": "Roll", "value": "2" },
          { "label": "Wipe", "value": "3" }, { "label": "Airport board", "value": "5" }, { "label": "Mix (changes each minute)", "value": "4" }] },
      { "type": "toggle", "messageKey": "SHAKE", "label": "Shake to light and animate", "defaultValue": true },
      { "type": "text", "defaultValue": "Battery saver changes the minutes as Still does and plays the whole face only when you shake the watch. The face stays still while you sleep and below 20% battery." }
    ]
  },
  {
    "type": "section",
    "items": [
      { "type": "heading", "defaultValue": "Weather" },
      { "type": "toggle", "messageKey": "UNITS", "label": "Fahrenheit", "defaultValue": false },
      { "type": "select", "messageKey": "WX_SOURCE", "label": "Source", "defaultValue": "0",
        "options": [ { "label": "Open-Meteo", "value": "0" }, { "label": "Same as the Weather app", "value": "1" } ],
        "description": "Same as the Weather app: the temperature and sky from the weather provider set on your watch, such as Aura AEMET, for your first weather location. Open-Meteo adds the rest for that same place. If the provider has nothing for it, Open-Meteo is used with the location below. If that first location is your current position and you have picked a city below, the city wins and Open-Meteo is used." },
      { "type": "toggle", "messageKey": "USE_GPS", "label": "Use phone location", "defaultValue": true },
      { "type": "input", "messageKey": "SEARCH", "label": "Search a city",
        "attributes": { "placeholder": "e.g. Tokyo, Teruel", "autocomplete": "off" } },
      { "type": "input", "messageKey": "CITY", "label": "Selected", "attributes": { "placeholder": "none yet" } },
      { "type": "input", "messageKey": "LAT", "label": "Latitude", "attributes": { "placeholder": "40.4168", "type": "text" } },
      { "type": "input", "messageKey": "LON", "label": "Longitude", "attributes": { "placeholder": "-3.7038", "type": "text" } },
      { "type": "text", "defaultValue": "Open-Meteo receives your location, the city you search for or your first Weather app location, rounded to about 1 km. Nothing else is sent to it." }
    ]
  },
  {
    "type": "section",
    "items": [
      { "type": "heading", "defaultValue": "Credits" },
      { "type": "text", "defaultValue": "Inspired by Retro Face by Limmat Studios. An independent implementation with its own code, font and weather art, not affiliated with or endorsed by Limmat Studios." },
      { "type": "text", "defaultValue": "Weather data by Open-Meteo.com (CC BY 4.0). Air quality from the Copernicus Atmosphere Monitoring Service (CAMS)." }
    ]
  },
  {
    "type": "section",
    "items": [
      { "type": "text", "defaultValue": "Aura Pixel v" + pkg.version + ", build " + require('./build'),
        "attributes": { "style": "text-align:center;color:#8aa0b6;font-size:12px;" } }
    ]
  },
  { "type": "submit", "defaultValue": "Save" }
];
