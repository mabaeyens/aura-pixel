// Aura Pixel PebbleKit JS: Clay settings + Open-Meteo weather bridge.
// The watch has no internet; this runs on the phone, fetches the current weather,
// eight hours of forecast and the sun times, and pushes them over AppMessage.
// Open-Meteo needs no API key.

var Clay = require('pebble-clay');
var clayConfig = require('./config');
var phoneWeather = require('./phone-weather');

var clay = new Clay(clayConfig, require('./clay-custom'));

var HOURLY = 8;
var TEMP_BIAS = 100;
var NIGHT_BIT = 0x80;
var REFRESH_MS = 30 * 60 * 1000;
var SENT_KEY = 'wx-sent';   // when the watch last acknowledged a forecast
var AQI_KEY = 'aqi';        // the last air quality reading, with its place and time
// The rows that need something beyond temperature and sky, as the watch and
// config.js number them. ROW_THREE shows three of the others.
var ROW_RAIN = 6, ROW_UV = 7, ROW_AQI = 8, ROW_WIND = 9, ROW_GUSTS = 10, ROW_THREE = 11;
var SLOTS = [ROW_RAIN, ROW_WIND, ROW_UV];   // ROW_THREE's defaults
var HOURLY_NAMES = {};
HOURLY_NAMES[ROW_RAIN] = ['precipitation_probability', 'WX_RAIN'];
HOURLY_NAMES[ROW_UV] = ['uv_index', 'WX_UV'];
HOURLY_NAMES[ROW_WIND] = ['wind_speed_10m', 'WX_WIND'];
HOURLY_NAMES[ROW_GUSTS] = ['wind_gusts_10m', 'WX_GUSTS'];
var AQI_MS = 60 * 60 * 1000;   // the model is hourly, so there is nothing newer to ask for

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

// What the bottom row shows, so that nothing else is asked for or sent.
function wanted() {
  var s = settings(), row = +s.ROW;
  if (row !== ROW_THREE) { return [row]; }
  return SLOTS.map(function (fallback, i) { return +s['SLOT' + (i + 1)] || fallback; });
}

function toMessage(d, fahrenheit, rows, windUnit) {
  var now = d.current.time;
  var h = d.hourly;
  // First hourly entry: the hour that contains "now".
  var first = 0;
  while (first + 1 < h.time.length && h.time[first + 1] <= now) { first++; }

  var hourly = [], extra = {}, windDir = [];
  var arrow = rows.indexOf(ROW_WIND) >= 0;
  for (var i = 0; i < HOURLY; i++) {
    var k = Math.min(first + i, h.time.length - 1);
    var t = Math.round(h.temperature_2m[k]) + TEMP_BIAS;
    hourly.push(Math.max(0, Math.min(255, t)), codeByte(h.weather_code[k], h.is_day[k]));
    if (arrow) {
      // the forecast says where it comes from, in degrees; the watch's arrow shows where it goes
      var from = h.wind_direction_10m[k];
      windDir[i] = typeof from === 'number' ? Math.round((from + 180) / 45) % 8 + 1 : 0;
    }
    rows.forEach(function (row) {
      var names = HOURLY_NAMES[row];
      if (!names) { return; }
      var v = h[names[0]][k];
      // 255 is the watch's "no reading"
      (extra[names[1]] = extra[names[1]] || [])[i] = typeof v === 'number' ? Math.max(0, Math.min(254, Math.round(v))) : 255;
    });
  }

  var message = {
    'WX_TEMP': Math.round(d.current.temperature_2m),
    'WX_CODE': codeByte(d.current.weather_code, d.current.is_day),
    'WX_HOURLY': hourly,
    'WX_WIND_UNIT': windUnit,
    'WX_BASE': h.time[first],
    'WX_SUN': int32Bytes([d.daily.sunrise[0], d.daily.sunset[0], d.daily.sunrise[1], d.daily.sunset[1]]),
    'WX_UNIT': fahrenheit ? 1 : 0
  };
  if (arrow) { message.WX_WIND_DIR = windDir; }
  Object.keys(extra).forEach(function (key) { message[key] = extra[key]; });
  return message;
}

function getJson(url, done, failed) {
  var xhr = new XMLHttpRequest();
  xhr.timeout = 15000;
  xhr.onload = function () {
    if (xhr.status < 200 || xhr.status >= 300) { console.log('weather: HTTP ' + xhr.status); failed(); return; }
    var data;
    try { data = JSON.parse(xhr.responseText); } catch (e) { console.log('weather: bad response'); failed(); return; }
    done(data);
  };
  xhr.onerror = xhr.ontimeout = function () { console.log('weather: request failed'); failed(); };
  xhr.open('GET', url);
  xhr.send();
}

// The European air quality index, only when the face shows it, and at most hourly
// for a place. `done` gets null when it is not wanted or not to be had.
function airQuality(lat, lon, done) {
  if (wanted().indexOf(ROW_AQI) < 0) { done(null); return; }
  var place = lat + ',' + lon, last = null;
  try { last = JSON.parse(localStorage.getItem(AQI_KEY)); } catch (e) {}
  if (last && last.place === place && Date.now() - last.at >= 0 && Date.now() - last.at < AQI_MS) { done(last.value); return; }
  getJson('https://air-quality-api.open-meteo.com/v1/air-quality?latitude=' + lat + '&longitude=' + lon + '&current=european_aqi',
    function (d) {
      var value = d.current && d.current.european_aqi;
      if (typeof value !== 'number') { done(null); return; }
      value = Math.round(value);
      localStorage.setItem(AQI_KEY, JSON.stringify({ place: place, at: Date.now(), value: value }));
      done(value);
    },
    function () { done(null); });
}

// The name for the date row: the place the weather is for, empty when that is the phone's position.
function placeName(phone) {
  var s = settings(), place = phone && phone.place;
  if (place) { return place.current ? '' : place.name || ''; }
  var useGps = (s.USE_GPS === undefined) ? true : s.USE_GPS;
  return !useGps && !isNaN(parseFloat(s.LAT)) && !isNaN(parseFloat(s.LON)) ? String(s.CITY || '') : '';
}

var fetches = 0;   // a slower, older fetch must not overwrite a newer one

function fetchWeather(lat, lon, phone) {
  var mine = ++fetches;
  var fahrenheit = !!settings().UNITS;
  var rows = wanted(), windUnit = +settings().WIND_UNIT || 0;
  var extra = rows.map(function (row) { return HOURLY_NAMES[row] ? ',' + HOURLY_NAMES[row][0] : ''; })
    .filter(function (name, i, all) { return all.indexOf(name) === i; }).join('') +
    (rows.indexOf(ROW_WIND) >= 0 ? ',wind_direction_10m' : '');
  lat = Number(lat).toFixed(2);
  lon = Number(lon).toFixed(2);
  // one request for all the weather: nine hours of it, and two days of sun times
  var url = 'https://api.open-meteo.com/v1/forecast?latitude=' + lat + '&longitude=' + lon +
            '&current=temperature_2m,weather_code,is_day' +
            '&hourly=temperature_2m,weather_code,is_day' + extra + '&forecast_hours=9' +
            (windUnit === 1 ? '&wind_speed_unit=mph' : windUnit === 2 ? '&wind_speed_unit=ms' : '') +
            '&daily=sunrise,sunset&forecast_days=2&timeformat=unixtime&timezone=auto' +
            (fahrenheit ? '&temperature_unit=fahrenheit' : '');
  getJson(url, function (d) {
    var message;
    try {
      phoneWeather.overlay(d, phone, d.hourly.time, fahrenheit, windUnit);
      message = toMessage(d, fahrenheit, rows, windUnit);
      message.CITY = placeName(phone);
    } catch (e) { console.log('weather: bad response'); return; }
    airQuality(lat, lon, function (aqi) {
      if (mine !== fetches) { return; }
      if (aqi !== null) { message.WX_AQI = aqi; }
      Pebble.sendAppMessage(message, function () {
        localStorage.setItem(SENT_KEY, String(Date.now()));
      });
    });
  }, function () {});
}

function locateAndFetch() {
  var s = settings();
  phoneWeather.get(String(s.WX_SOURCE) === '1', locate, locateAndFetch);
}

// The provider's location comes first; without one, the face's own setting.
function locate(phone) {
  var s = settings(), place = phone && phone.place;
  if (place && !place.current) { fetchWeather(place.lat, place.lon, phone); return; }
  var lat = parseFloat(s.LAT), lon = parseFloat(s.LON);
  // Phone location unless it is switched off and a city has been picked.
  var useGps = (s.USE_GPS === undefined) ? true : s.USE_GPS;
  // A picked city wins over the phone's position, and over a reading for that position.
  if ((!place || place.current) && !useGps && !isNaN(lat) && !isNaN(lon)) {
    fetchWeather(lat, lon, null);
    return;
  }
  navigator.geolocation.getCurrentPosition(
    function (pos) { fetchWeather(pos.coords.latitude, pos.coords.longitude, phone); },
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
