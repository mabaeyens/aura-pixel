var pkg = require('../../package.json');

// Values are indexes into the tables in src/c/aura-pixel.c.
var THEMES = [
  { "label": "Aura", "value": "0" },
  { "label": "Christmas", "value": "1" },
  { "label": "Ocean", "value": "2" },
  { "label": "Sunset", "value": "3" },
  { "label": "Neon", "value": "4" },
  { "label": "Mono", "value": "5" },
  { "label": "Paper (light)", "value": "6" }
];

var ACCENTS = [{ "label": "Scheme default", "value": "-1" }].concat(
  ['Red', 'Orange', 'Amber', 'Lime', 'Green', 'Cyan', 'Blue', 'Violet', 'Magenta', 'Pink']
    .map(function (name, i) { return { "label": name, "value": String(i) }; }));

module.exports = [
  {
    "type": "section",
    "items": [
      { "type": "heading", "defaultValue": "Look" },
      { "type": "select", "messageKey": "LAYOUT", "label": "Layout", "defaultValue": "1",
        "options": [{ "label": "Classic", "value": "0" }, { "label": "Sun path", "value": "1" },
          { "label": "Sky", "value": "2" }, { "label": "Ramp", "value": "3" }, { "label": "Stack", "value": "4" }] },
      { "type": "select", "messageKey": "THEME", "label": "Colour scheme", "defaultValue": "0", "options": THEMES },
      { "type": "select", "messageKey": "ACCENT", "label": "Accent", "defaultValue": "-1", "options": ACCENTS },
      { "type": "select", "messageKey": "ANIMATE", "label": "Animation", "defaultValue": "1",
        "options": [{ "label": "Still", "value": "0" }, { "label": "Battery saver", "value": "2" }, { "label": "Animated", "value": "1" }] },
      { "type": "select", "messageKey": "CLOCK_FX", "label": "Clock effect", "defaultValue": "0",
        "options": [{ "label": "Assemble", "value": "0" }, { "label": "Drop", "value": "1" }, { "label": "Roll", "value": "2" },
          { "label": "Wipe", "value": "3" }, { "label": "Airport board", "value": "5" }, { "label": "Mix (changes each minute)", "value": "4" }] },
      { "type": "text", "defaultValue": "Animated plays the whole screen on each new minute. Battery saver only moves the digits that change. Both play it all on a shake. Still never moves. A shake also lights the screen for 3 seconds." }
    ]
  },
  {
    "type": "section",
    "items": [
      { "type": "heading", "defaultValue": "Content" },
      { "type": "toggle", "messageKey": "SHOW_DATE", "label": "Date row (all layouts but Ramp)", "defaultValue": true },
      { "type": "select", "messageKey": "SIDE", "label": "Weather side (Stack)", "defaultValue": "0",
        "options": [{ "label": "Right", "value": "0" }, { "label": "Left", "value": "1" }] },
      { "type": "toggle", "messageKey": "SHOW_WEEK", "label": "Week number", "defaultValue": true },
      { "type": "select", "messageKey": "HOURS", "label": "Forecast hours", "defaultValue": "3",
        "options": [{ "label": "1", "value": "1" }, { "label": "2", "value": "2" }, { "label": "3", "value": "3" }] },
      { "type": "select", "messageKey": "ROW", "label": "Bottom row", "defaultValue": "1",
        "options": [
          { "label": "Off (more room for the rest)", "value": "0" },
          { "label": "Sunrise / sunset", "value": "1" },
          { "label": "Steps", "value": "2" },
          { "label": "Battery", "value": "3" },
          { "label": "Heart rate", "value": "4" }
        ] },
      { "type": "text", "defaultValue": "Classic, Ramp and Stack show this as a bottom row, and Off gives its space to the rest. In Sun path and Sky, steps, battery or heart rate replace the third forecast hour. Sky shows the next sunrise or sunset unless this is Off." }
    ]
  },
  {
    "type": "section",
    "items": [
      { "type": "heading", "defaultValue": "Weather" },
      { "type": "toggle", "messageKey": "UNITS", "label": "Fahrenheit (off = Celsius)", "defaultValue": false },
      { "type": "toggle", "messageKey": "USE_GPS", "label": "Use phone location (off = the city below)", "defaultValue": true },
      { "type": "input", "messageKey": "SEARCH", "label": "Search a city",
        "attributes": { "placeholder": "e.g. Tokyo, Teruel", "autocomplete": "off" } },
      { "type": "input", "messageKey": "CITY", "label": "Selected", "attributes": { "placeholder": "none yet" } },
      { "type": "text", "defaultValue": "Picking a city fills in its coordinates. Weather from Open-Meteo." },
      { "type": "input", "messageKey": "LAT", "label": "Latitude", "attributes": { "placeholder": "40.4168", "type": "text" } },
      { "type": "input", "messageKey": "LON", "label": "Longitude", "attributes": { "placeholder": "-3.7038", "type": "text" } }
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
