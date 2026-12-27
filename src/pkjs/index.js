// Aura Pixel PebbleKit JS: Clay settings + Open-Meteo weather bridge.
// The watch has no internet; this runs on the phone, fetches the current weather,
// eight hours of forecast and the sun times, and pushes them over AppMessage.
// Open-Meteo needs no API key.

var Clay = require('pebble-clay');
var clayConfig = require('./config');

var clay = new Clay(clayConfig, require('./clay-custom'));

var HOURLY = 8;
var TEMP_BIAS = 100;
var NIGHT_BIT = 0x80;
var REFRESH_MS = 30 * 60 * 1000;
var SENT_KEY = 'wx-sent';   // when the watch last acknowledged a forecast

function settings() {
  try { return JSON.parse(localStorage.getItem('clay-settings')) || {}; }
  catch (e) { return {}; }
}

function int32Bytes(values) {
  var out = [];
  values.forEach(function (v) {
    out.push(v & 255, (v >> 8) & 255, (v >> 16) & 255, (v >> 24) & 255);
  });
  return out;
}

function codeByte(code, isDay) {
  return (code | 0) | (isDay ? 0 : NIGHT_BIT);
}

function toMessage(d, fahrenheit) {
  var now = d.current.time;
  var h = d.hourly;
  // First hourly entry: the hour that contains "now".
  var first = 0;
  while (first + 1 < h.time.length && h.time[first + 1] <= now) { first++; }

  var hourly = [];
  for (var i = 0; i < HOURLY; i++) {
    var k = Math.min(first + i, h.time.length - 1);
    var t = Math.round(h.temperature_2m[k]) + TEMP_BIAS;
    hourly.push(Math.max(0, Math.min(255, t)), codeByte(h.weather_code[k], h.is_day[k]));
  }

  return {
    'WX_TEMP': Math.round(d.current.temperature_2m),
    'WX_CODE': codeByte(d.current.weather_code, d.current.is_day),
    'WX_HOURLY': hourly,
    'WX_BASE': h.time[first],
    'WX_SUN': int32Bytes([d.daily.sunrise[0], d.daily.sunset[0], d.daily.sunrise[1], d.daily.sunset[1]]),
    'WX_UNIT': fahrenheit ? 1 : 0
  };
}

function fetchWeather(lat, lon) {
  var fahrenheit = !!settings().UNITS;
  var url = 'https://api.open-meteo.com/v1/forecast?latitude=' + Number(lat).toFixed(2) + '&longitude=' + Number(lon).toFixed(2) +
            '&current=temperature_2m,weather_code,is_day' +
            '&hourly=temperature_2m,weather_code,is_day' +
            '&daily=sunrise,sunset&forecast_days=2&timeformat=unixtime&timezone=auto' +
            (fahrenheit ? '&temperature_unit=fahrenheit' : '');
  var xhr = new XMLHttpRequest();
  xhr.timeout = 15000;
  // On any failure nothing is sent: the watch keeps its last forecast and ages it.
  xhr.onload = function () {
    if (xhr.status < 200 || xhr.status >= 300) { console.log('weather: HTTP ' + xhr.status); return; }
    try {
      Pebble.sendAppMessage(toMessage(JSON.parse(xhr.responseText), fahrenheit), function () {
        localStorage.setItem(SENT_KEY, String(Date.now()));
      });
    } catch (e) { console.log('weather: bad response'); }
  };
  xhr.onerror = xhr.ontimeout = function () { console.log('weather: request failed'); };
  xhr.open('GET', url);
  xhr.send();
}

function locateAndFetch() {
  var s = settings();
  var lat = parseFloat(s.LAT), lon = parseFloat(s.LON);
  // Phone location unless it is switched off and a city has been picked.
  var useGps = (s.USE_GPS === undefined) ? true : s.USE_GPS;
  if (!useGps && !isNaN(lat) && !isNaN(lon)) {
    fetchWeather(lat, lon);
    return;
  }
  navigator.geolocation.getCurrentPosition(
    function (pos) { fetchWeather(pos.coords.latitude, pos.coords.longitude); },
    function () { console.log('weather: no location'); },
    { timeout: 15000, maximumAge: 600000 }
  );
}

Pebble.addEventListener('ready', function () {
  // The face restarts after every visit to the menu, so skip the fetch while the
  // last forecast is fresh. A watch that has lost it asks for one itself.
  var age = Date.now() - Number(localStorage.getItem(SENT_KEY) || 0);
  if (age < 0 || age >= REFRESH_MS) { locateAndFetch(); }
  setInterval(locateAndFetch, REFRESH_MS);
});

Pebble.addEventListener('appmessage', locateAndFetch);

// Fetch again once Clay has stored and sent the new settings.
Pebble.addEventListener('webviewclosed', function (e) {
  if (e && e.response) {
    localStorage.removeItem(SENT_KEY);   // new settings: the last forecast no longer counts
    setTimeout(locateAndFetch, 1500);
  }
});
