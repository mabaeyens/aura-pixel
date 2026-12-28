// Runs on the generated settings page (Clay injects it with toString, so it must
// be fully self-contained): the Aura header and styling, a worldwide city
// typeahead and a live preview of the face. The preview is a JavaScript copy of
// the drawing code in src/c/aura-pixel.c: change both together.
module.exports = function clayCustom() {
  var clayConfig = this;
  var css = [
    'body{background:#0e1116;color:#e6edf3;}',
    '#aura-hd{padding:10px 16px;text-align:center;font-size:15px;font-weight:700;',
      'letter-spacing:5px;color:#fff;background:linear-gradient(160deg,#20344f,#0e1116);}',
    '.section.fold>.component-heading{cursor:pointer;position:relative;}',
    '.section.fold>.component-heading:after{content:"\u25BE";display:block !important;position:absolute;right:18px;left:auto;top:50%;bottom:auto;',
      'width:auto;height:auto;border:0;background:none;margin:-.6em 0 0;font-size:20px;line-height:1.2;color:#c3d0de;}',
    '.section.fold.shut>.component-heading:after{content:"\u25B8";}',
    '.section.fold.shut>:not(.component-heading){display:none !important;}',
    '.section{margin:16px 12px;border-radius:16px;overflow:hidden;',
      'background:#171d27;box-shadow:0 1px 6px rgba(0,0,0,.45);}',
    '.item{padding:15px 18px;}',
    '.label{font-size:16px;letter-spacing:.2px;color:#e6edf3;}',
    '.description{color:#8aa0b6;}',
    '.input{border-radius:10px;padding:12px;}',
    '.component-submit .button,.button{margin:18px 12px;border:0;border-radius:14px;',
      'padding:15px;font-size:17px;letter-spacing:2px;text-transform:uppercase;color:#04222b;',
      'background:linear-gradient(90deg,#2ec4b6,#1f8fb0);}'
  ].join('');
  var st = document.createElement('style');
  st.innerHTML = css;
  document.head.appendChild(st);

  this.on(this.EVENTS.AFTER_BUILD, function () {
    if (document.getElementById('aura-hd')) { return; }
    var hd = document.createElement('div');
    hd.id = 'aura-hd';
    hd.innerHTML = 'AURA PIXEL';
    document.body.insertBefore(hd, document.body.firstChild);
  });

  // Each section with a heading folds under it, all but the first closed. A
  // setting that does nothing with the current choices is hidden.
  clayConfig.on(clayConfig.EVENTS.AFTER_BUILD, function () {
    var sections = document.querySelectorAll('.section'), open = true;
    Array.prototype.forEach.call(sections, function (section) {
      var head = section.firstElementChild;
      if (!head || head.className.indexOf('component-heading') < 0) { return; }
      section.classList.add('fold');
      if (!open) { section.classList.add('shut'); }
      open = false;
      head.onclick = function () { section.classList.toggle('shut'); };
    });

    function get(key) { var item = clayConfig.getItemByMessageKey(key); return item ? item.get() : undefined; }
    function show(item, on) { if (item) { if (on) { item.show(); } else { item.hide(); } } }
    function sync() {
      var layout = +get('LAYOUT'), row = +get('ROW'), style = +get('ROW_STYLE');
      var values = row >= 2, sunPath = layout === 1;   // every row but Off and the sun
      show(clayConfig.getItemByMessageKey('STATION_SKY'), layout === 6);
      show(clayConfig.getItemByMessageKey('LIGHT_FROM'), +get('MODE') === 3);
      show(clayConfig.getItemByMessageKey('DARK_FROM'), +get('MODE') === 3);
      show(clayConfig.getItemById('NOTE_SUN'), sunPath && values);
      show(clayConfig.getItemByMessageKey('HOURS'), !(sunPath && row === 11));
      clayConfig.getItemById('NOTE_SUN').set('In Sun path ' + (row === 11 ? 'the three readings take the place of the forecast hours.'
                                                               : 'this takes the place of the third forecast hour.'));
      var shown = row === 11 ? [1, 2, 3].map(function (i) { return +get('SLOT' + i); }) : [row];
      [1, 2, 3].forEach(function (i) { show(clayConfig.getItemByMessageKey('SLOT' + i), row === 11); });
      show(clayConfig.getItemByMessageKey('WIND_UNIT'), shown.indexOf(9) >= 0 || shown.indexOf(10) >= 0);
      // the sunset row takes a style too, except where it is drawn another way
      show(clayConfig.getItemByMessageKey('ROW_STYLE'), (values || (row === 1 && layout !== 6)) && row !== 11 && !sunPath);
      show(clayConfig.getItemByMessageKey('STEP_GOAL'), (row === 2 || row === 5) && style === 1 && !sunPath);
      show(clayConfig.getItemByMessageKey('CLOCK_FX'), +get('ANIMATE') !== 0);
      ['SEARCH', 'CITY', 'LAT', 'LON'].forEach(function (key) {
        show(clayConfig.getItemByMessageKey(key), !get('USE_GPS'));
      });
    }
    ['LAYOUT', 'ROW', 'ROW_STYLE', 'ANIMATE', 'USE_GPS', 'MODE', 'SLOT1', 'SLOT2', 'SLOT3'].forEach(function (key) {
      var item = clayConfig.getItemByMessageKey(key);
      if (item) { item.on('change', sync); }
    });
    sync();
  });

  // Worldwide city typeahead under the "Search a city" box. A declarative Clay
  // config cannot do this, so it is wired here (this whole function is injected
  // into the config page as a string, so it must stay self-contained: no
  // require, no closures over module scope). Debounced query against the keyless
  // Open-Meteo geocoder; a tap fills CITY / LAT / LON and turns GPS off.
  clayConfig.on(clayConfig.EVENTS.AFTER_BUILD, function () {
    var searchItem = clayConfig.getItemByMessageKey('SEARCH');
    if (!searchItem || !searchItem.$element) { return; }

    var box = document.createElement('div');
    box.style.margin = '0 0 6px 0';
    box.style.background = '#171d27';
    searchItem.$element[0].appendChild(box);   // minified list: [0] is the raw node (not jQuery .get(0))

    var timer = null;

    function setVal(key, value) {
      var item = clayConfig.getItemByMessageKey(key);
      if (item) { try { item.set(value); } catch (e) {} }
    }

    function pick(r) {
      setVal('CITY', r.name);
      setVal('LAT', String(r.lat));
      setVal('LON', String(r.lon));
      setVal('USE_GPS', false);   // picking a city means "use this city"
      box.innerHTML = '';
    }

    function render(rows) {
      box.innerHTML = '';
      for (var i = 0; i < rows.length; i++) {
        (function (r) {
          var row = document.createElement('div');
          row.textContent = r.label;
          row.style.padding = '12px 18px';
          row.style.borderBottom = '1px solid #2a3340';
          row.style.color = '#e6edf3';
          row.style.cursor = 'pointer';
          row.onclick = function () { pick(r); };
          box.appendChild(row);
        })(rows[i]);
      }
    }

    function search(q) {
      var url = 'https://geocoding-api.open-meteo.com/v1/search?name=' +
        encodeURIComponent(q) + '&count=8&language=en&format=json';
      var req = new XMLHttpRequest();
      req.open('GET', url, true);
      req.onload = function () {
        if (req.status < 200 || req.status >= 300) { render([]); return; }
        var rows = [];
        try {
          var j = JSON.parse(req.responseText);
          var res = j.results || [];
          for (var i = 0; i < res.length; i++) {
            var x = res[i];
            var parts = [x.name];
            if (x.admin1) { parts.push(x.admin1); }
            if (x.country) { parts.push(x.country); }
            rows.push({ name: x.name, lat: x.latitude, lon: x.longitude, label: parts.join(', ') });
          }
        } catch (e) {}
        render(rows);
      };
      req.onerror = function () { render([]); };
      req.send();
    }

    searchItem.$manipulatorTarget.on('keyup', function () {
      if (timer) { clearTimeout(timer); }
      var q = String(searchItem.get() || '').trim();
      if (q.length < 2) { box.innerHTML = ''; return; }
      timer = setTimeout(function () { search(q); }, 300);
    });
  });

  // ---- Preview ---------------------------------------------------------------
  // Function for function after aura-pixel.c, at rest and through a burst.
  var FONT = {"A":[14,17,17,31,17,17,17],"B":[30,17,17,30,17,17,30],"C":[14,17,16,16,16,17,14],"D":[30,17,17,17,17,17,30],"E":[31,16,16,30,16,16,31],"F":[31,16,16,30,16,16,16],"G":[14,17,16,23,17,17,15],"H":[17,17,17,31,17,17,17],"I":[14,4,4,4,4,4,14],"J":[7,2,2,2,2,18,12],"K":[17,18,20,24,20,18,17],"L":[16,16,16,16,16,16,31],"M":[17,27,21,21,17,17,17],"N":[17,25,21,19,17,17,17],"O":[14,17,17,17,17,17,14],"P":[30,17,17,30,16,16,16],"Q":[14,17,17,17,21,18,13],"R":[30,17,17,30,20,18,17],"S":[14,16,16,14,1,1,14],"T":[31,4,4,4,4,4,4],"U":[17,17,17,17,17,17,14],"V":[17,17,17,17,17,10,4],"W":[17,17,17,21,21,21,10],"X":[17,17,10,4,10,17,17],"Y":[17,17,10,4,4,4,4],"Z":[31,1,2,4,8,16,31],"0":[14,17,17,17,17,17,14],"1":[4,12,4,4,4,4,14],"2":[14,17,1,6,8,16,31],"3":[14,1,1,14,1,1,14],"4":[2,6,10,18,31,2,2],"5":[30,16,30,1,1,17,14],"6":[14,16,16,30,17,17,14],"7":[31,1,2,4,8,8,8],"8":[14,17,17,14,17,17,14],"9":[14,17,17,15,1,1,14]," ":[0,0,0,0,0,0,0],":":[0,4,4,0,4,4,0],"%":[25,26,2,4,8,11,19],"+":[0,4,4,31,4,4,0],"-":[0,0,0,31,0,0,0],".":[0,0,0,0,0,12,12],"/":[1,2,2,4,8,8,16],"\u00b0":[12,18,18,12,0,0,0]};
  var DIGITS = [[62,127,99,99,99,99,99,99,99,127,62],[12,28,60,12,12,12,12,12,12,63,63],[62,127,99,3,7,14,28,56,112,127,127],[62,127,3,3,62,62,3,3,3,127,62],[6,14,30,54,102,102,127,127,6,6,6],[126,127,96,96,126,127,3,3,99,127,62],[62,127,96,96,126,127,99,99,99,127,62],[127,127,3,7,6,14,12,28,24,24,24],[62,127,99,99,62,62,99,99,99,127,62],[62,127,99,99,127,63,3,3,3,127,62]];
  var ICONS = [[[64,584,272,224,1772,224,272,584,64],[0,0,0,0,0,0,0,0,0],[0,0,0,0,0,0,0,0,0]],[[8,34,28,29,28,0,0,0,0],[0,0,0,0,896,1984,4064,4080,2016],[0,0,0,0,0,0,0,0,0]],[[0,0,0,0,0,0,0,0,0],[0,112,248,2044,4094,4095,4095,2046,0],[0,0,0,0,0,0,0,0,0]],[[0,0,0,0,0,0,0,0,0],[0,1020,0,4095,0,2046,0,1020,0],[0,0,0,0,0,0,0,0,0]],[[0,0,0,0,0,0,0,0,0],[112,248,1020,2046,2046,1020,0,0,0],[0,0,0,0,0,0,0,292,584]],[[0,0,0,0,0,0,0,0,0],[112,248,1020,2046,2046,1020,0,1092,272],[0,0,0,0,0,0,0,0,0]],[[0,0,0,0,0,48,96,48,64],[112,248,1020,2046,2046,0,0,0,0],[0,0,0,0,0,0,0,0,0]],[[8,2,0,1,0,0,0,0,0],[0,224,496,2040,4092,4092,2040,0,0],[0,0,0,0,0,0,0,584,1168]],[[768,1538,3591,3586,3840,3968,4088,2032,992],[0,0,0,0,0,0,0,0,0],[0,0,0,0,0,0,0,0,0]],[[24,48,48,56,31,14,0,0,0],[0,0,0,0,896,1984,4064,4080,2016],[0,0,0,0,0,0,0,0,0]],[[24,48,16,8,7,6,0,0,0],[0,0,896,1984,4064,4080,2016,0,0],[0,0,0,0,0,0,0,584,1168]]];
  // the 64 colours as the watch screen shows them, in r, g, b order
  var SCREEN = '000000001e410043870068ca2b4a2c27514f16638d007dce5e98605c9b7257a5a24cb4db8ee3918ee69e8aebc084f5f14a161b48274840488a2f6bcc564e365454544f67904180d0759a64759d7671a6a469b5dd9ee5949de7a09becc295f6f299353f983e5a9556948f74d29d5b4d9d60649a70999587d5afa072aea382abababa7bae2c9e89dc9eaa7c7f0c8c3f9f7e35462e25874e16aa3de83dce66e6be6727ce37fa7e194dff1aa86f1ad93efb5b8ecc3ebffeeabfff1b5fff6d3ffffff';
  var THEMES = [
    //  bg       fg        dim       rule      accent    panel     sun       cloud     water     moon      temp  festive
    [0x000000, 0xFFFFFF, 0xAAAAAA, 0x555555, 0xFF5555, 0x000055, 0xFFFF00, 0xFFFFFF, 0x55AAFF, 0xFFFFAA, 0, 0],
    [0x005500, 0xFFFFFF, 0xAAFFAA, 0x00AA55, 0xFF0000, 0x550000, 0xFFFF55, 0xFFFFFF, 0xAAFFFF, 0xFFFFAA, 0xFFFF55, 1],
    [0x000055, 0xFFFFFF, 0xAAFFFF, 0x0055AA, 0x00FFFF, 0x0055AA, 0xFFFF55, 0xAAFFFF, 0x00FFFF, 0xFFFFFF, 0xAAFFFF, 0],
    [0x550055, 0xFFFFAA, 0xFFAAAA, 0xAA0055, 0xFF5500, 0xAA0055, 0xFFFF00, 0xFFAAAA, 0xFFAA00, 0xFFFFAA, 0xFFAA00, 0],
    [0x000000, 0x00FFFF, 0xFF55FF, 0x5500AA, 0xFF00AA, 0x000000, 0xFFFF00, 0x00FFFF, 0xFF00FF, 0xFFFFAA, 0xAAFF00, 0],
    [0x000000, 0xFFFFFF, 0xAAAAAA, 0x555555, 0xFFFFFF, 0x000000, 0xFFFFFF, 0xAAAAAA, 0xAAAAAA, 0xFFFFFF, 0xFFFFFF, 0]
  ].map(toTheme);
  var LIGHT_THEMES = [
    [0xFFFFFF, 0x000000, 0x555555, 0x000000, 0xFF5500, 0x0000AA, 0xFFFF00, 0xFFFFFF, 0x55AAFF, 0xFFFFAA, 0, 0],
    [0xFFFFFF, 0x005500, 0xAA0000, 0x005500, 0xFF0000, 0x550000, 0xFFFF55, 0xFFFFFF, 0xAAFFFF, 0xFFFFAA, 0xAA0000, 1],
    [0xFFFFFF, 0x000055, 0x0055AA, 0x000055, 0x0055FF, 0x0055AA, 0xFFFF55, 0xAAFFFF, 0x00FFFF, 0xFFFFFF, 0x0000AA, 0],
    [0xFFFFAA, 0x550055, 0xAA0055, 0x550055, 0xFF5500, 0xAA0055, 0xFFFF00, 0xFFAAAA, 0xFFAA00, 0xFFFFAA, 0xAA0000, 0],
    [0xFFFFFF, 0x5500AA, 0xAA00AA, 0x5500AA, 0xFF00AA, 0x550055, 0xFFFF00, 0x00FFFF, 0xFF00FF, 0xFFFFAA, 0x0000FF, 0],
    [0xFFFFFF, 0x000000, 0x555555, 0x000000, 0x000000, 0x555555, 0xFFFFFF, 0xAAAAAA, 0xAAAAAA, 0xFFFFFF, 0x000001, 0]
  ].map(toTheme);
  function toTheme(t) {
    return { bg: t[0], fg: t[1], dim: t[2], rule: t[3], accent: t[4], panel: t[5], sun: t[6],
             cloud: t[7], water: t[8], moon: t[9], temp: t[10], festive: !!t[11] };
  }
  var ACCENT = [0xFF5555, 0xFF5500, 0xFFAA00, 0xAAFF00, 0x00AA55, 0x00FFFF, 0x55AAFF, 0xAA55FF, 0xFF00AA, 0xFFAAFF];

  var THEME_MONO = 5, THEME_PAPER = 6;
  var NIGHT = 0x80, TEMP_BIAS = 100, HOURLY = 8;
  var FRAMES = 28, BUILD_FRAMES = 8, SCROLL_FRAMES = 10, CLOCK_FRAMES = 10, FRAME_MS = 90;
  var W = 200, H = 228, ICON_W = 12, ICON_H = 9;
  var LAYOUT_CLASSIC = 0, LAYOUT_SUN = 1, LAYOUT_RAMP = 3, LAYOUT_BOARD = 5, LAYOUT_STATION = 6;
  var ROW_OFF = 0, ROW_SUN = 1, ROW_STEPS = 2, ROW_BATTERY = 3, ROW_HEART = 4, ROW_DISTANCE = 5, ROW_RAIN = 6, ROW_UV = 7, ROW_AQI = 8, ROW_WIND = 9, ROW_GUSTS = 10, ROW_THREE = 11;
  var FX_ASSEMBLE = 0, FX_DROP = 1, FX_ROLL = 2, FX_WIPE = 3, FX_MIX = 4, FX_BOARD = 5;
  var BOARD_FRAMES = 21;

  var px = new Array(W * H);
  // Settings, weather, the moment shown and the burst frame (-1 at rest).
  var S, WX, NOW, frame = -1, buildAll = false, sTime = '', sPrev = '';

  function div(a, b) { return (a / b) | 0; }   // C integer division
  var light = false;   // the mode of the frame being drawn
  function theme() { return (light ? LIGHT_THEMES : THEMES)[S.theme]; }
  var UPTO = [-6, -1, 2, 5, 8, 11, 14, 17, 20, 23, 26, 32, 36, 40];
  var RAMP = [0xAA00FF, 0xAA55FF, 0x5555FF, 0x0055FF, 0x00AAFF, 0x00FFFF, 0x00FFAA,
              0x55FF55, 0xAAFF00, 0xFFFF00, 0xFFFF00, 0xFFAA00, 0xFF5500, 0xFF0000, 0xFF0055];
  var PAPER_RAMP = [0xAA00FF, 0x5500AA, 0x0000AA, 0x0000FF, 0x0055AA, 0x005555, 0x005555,
                    0x005500, 0x555500, 0xAA5500, 0xAA5500, 0xFF0000, 0xAA0000, 0x550000, 0x550000];
  function rampColour(t) {
    var i = 0;
    while (i < 14 && t >= UPTO[i]) { i++; }
    return light ? PAPER_RAMP[i] : RAMP[i];
  }
  function celsius(t) { return WX.fahrenheit ? div((t - 32) * 5, 9) : t; }
  function tempColor(t) {
    if (theme().temp) { return theme().temp; }
    var c = rampColour(celsius(t));
    if (light || S.theme !== 0) { return c; }
    if (c === 0xAA00FF) { return 0xAA55FF; }
    if (c === 0xAA55FF) { return 0xAAAAFF; }
    return c === 0x5555FF || c === 0x0055FF ? 0x55AAFF : c;
  }

  function accent() {
    if (S.accent >= 0) { return ACCENT[S.accent]; }
    if (S.theme !== 0) { return theme().accent; }
    var now = currentWeather();
    return now ? tempColor(now.temp) : theme().dim;
  }

  function fill(x, y, w, h, c) {
    var x1 = Math.min(W, x + w), y1 = Math.min(H, y + h);
    for (var j = Math.max(0, y); j < y1; j++) {
      for (var i = Math.max(0, x); i < x1; i++) { px[j * W + i] = c; }
    }
  }

  function fillRound(x, y, w, h, rad, c) {
    for (var j = 0; j < h; j++) {
      for (var i = 0; i < w; i++) {
        var dx = i < rad ? rad - i : i >= w - rad ? i - (w - rad - 1) : 0;
        var dy = j < rad ? rad - j : j >= h - rad ? j - (h - rad - 1) : 0;
        if (dx * dx + dy * dy > rad * rad + rad) { continue; }
        fill(x + i, y + j, 1, 1, c);
      }
    }
  }

  function textWidth(s, k) { return s.length * 6 * k - k; }

  function textXY(x, y, s, kx, ky, c) {
    for (var n = 0; n < s.length; n++, x += 6 * kx) {
      var g = FONT[s.charAt(n)];
      if (!g) { continue; }
      for (var row = 0; row < 7; row++) {
        for (var col = 0; col < 5; col++) {
          if (g[row] & (16 >> col)) { fill(x + col * kx, y + row * ky, kx, ky, c); }
        }
      }
    }
  }

  function text(x, y, s, k, c) { textXY(x, y, s, k, k, c); }
  function textRight(right, y, s, k, c) { text(right - textWidth(s, k), y, s, k, c); }

  function hash(a, b) {
    return ((Math.imul(a * 73 + 11, 2654435761 | 0) ^ Math.imul(b * 151 + 7, 40503)) >>> 7) & 0x7FFF;
  }

  function slide(distance, delay) {
    if (frame < 0) { return 0; }
    var t = Math.max(0, frame - delay);
    if (t >= SCROLL_FRAMES) { return 0; }
    var left = SCROLL_FRAMES - t;
    return div(distance * left * left, SCROLL_FRAMES * SCROLL_FRAMES);
  }

  function clockFx() {
    var mix = [FX_ASSEMBLE, FX_DROP, FX_ROLL, FX_WIPE, FX_BOARD];
    return S.clockfx !== FX_MIX ? S.clockfx : mix[Math.floor(NOW / 60) % mix.length];
  }

  function roundDot(x, y, w, h, c) {
    if (S.beads && w === 5) { w = 6; }
    fill(x + 1, y, w - 2, h, c);
    fill(x, y + 1, w, h - 2, c);
  }

  // The first dot of a digit's top row takes the accent.
  function dotColour(d, row, col, colour) {
    var r = 0, k = 0;
    while (!DIGITS[d][r]) { r++; }
    while (!(DIGITS[d][r] & (64 >> k))) { k++; }
    return row === r && col === k ? accent() : colour;
  }

  function drawBoardDigit(d, x, y, pw, ph, build, seed, colour) {
    for (var row = 0; row < 11; row++) {
      for (var col = 0; col < 7; col++) {
        var cell = seed * 100 + row * 7 + col;
        var on = build < 5 + 2 * seed + hash(cell, 1) % 8 ? hash(cell, build + 2) % 2 : DIGITS[d][row] & (64 >> col);
        if (on) { roundDot(x + col * pw, y + row * ph, pw - 1, ph - 1, dotColour(d, row, col, colour)); }
      }
    }
  }

  function drawDots(d, x, y, pw, ph, shift, from, to, colour) {
    for (var row = 0; row < 11; row++) {
      var at = row + shift;
      if (at < 0 || at > 10) { continue; }
      for (var col = 0; col < 7; col++) {
        var dot = x + col * pw;
        if (!(DIGITS[d][row] & (64 >> col)) || dot < from || dot >= to) { continue; }
        roundDot(dot, y + at * ph, pw - 1, ph - 1, dotColour(d, row, col, colour));
      }
    }
  }

  function drawDigit(d, old, x, y, pw, ph, build, seed, colour) {
    var fx = clockFx();
    if (fx === FX_BOARD && build >= 0 && build < BOARD_FRAMES) {
      drawBoardDigit(d, x, y, pw, ph, build, seed, colour);
      return;
    }
    var moving = fx !== FX_BOARD && build >= 0 && build < (fx === FX_ASSEMBLE ? BUILD_FRAMES : CLOCK_FRAMES);
    if (moving && fx === FX_ROLL) {
      var shift = div(build * 12, CLOCK_FRAMES);
      if (old >= 0) { drawDots(old, x, y, pw, ph, -shift, 0, W, colour); }
      drawDots(d, x, y, pw, ph, 12 - shift, 0, W, colour);
      return;
    }
    if (moving && fx === FX_WIPE) {
      var edge = div(build * W, CLOCK_FRAMES);
      drawDots(d, x, y, pw, ph, 0, 0, edge, colour);
      if (old >= 0) { drawDots(old, x, y, pw, ph, 0, edge + 6, W, colour); }
      return;
    }
    for (var row = 0; row < 11; row++) {
      for (var col = 0; col < 7; col++) {
        if (!(DIGITS[d][row] & (64 >> col))) { continue; }
        var dx = 0, dy = 0, left;
        if (moving && fx === FX_ASSEMBLE) {
          var h = hash(seed * 100 + row, col);
          left = BUILD_FRAMES - build;
          if (h % 4 === 0 && build < 2) { continue; }
          dx = div((h % 15 - 7) * left, 3);
          dy = div(((h >> 4) % 15 - 7) * left, 3);
        } else if (moving) {
          var t = build - (div(col, 2) + div(10 - row, 4));
          if (t < 0) { continue; }
          left = t < 5 ? 5 - t : 0;
          dy = div(-(left * left) * (y + 11 * ph), 25);
        }
        roundDot(x + col * pw + dx, y + row * ph + dy, pw - 1, ph - 1, dotColour(d, row, col, colour));
      }
    }
  }


  function wipeBar(x, w, y, h, colour) {
    if (clockFx() !== FX_WIPE || frame < 0 || frame >= CLOCK_FRAMES) { return; }
    var edge = div(frame * W, CLOCK_FRAMES) + 2;
    if (edge >= x && edge < x + w) { fill(edge, y, 3, h, colour); }
  }

  function digitAt(s, j) { return /[0-9]/.test(s.charAt(j)) ? +s.charAt(j) : -1; }

  function drawClock(y, pw, ph) {
    var dw = 7 * pw - 1, cw = 2 * pw - 1, sp = pw - 2;
    var digits = sTime.length - 1;
    var x = div(W - (digits * dw + cw + digits * sp), 2);
    var offset = sPrev.length - sTime.length;
    for (var i = 0; i < sTime.length; i++) {
      if (sTime.charAt(i) === ':') {
        for (var row = 0; row < 2; row++) {
          var cy = y + (row ? 7 : 3) * ph - div(ph, 2);
          for (var a = 0; a < 2; a++) {
            for (var b = 0; b < 2; b++) { roundDot(x + a * pw, cy + b * ph, pw - 1, ph - 1, accent()); }
          }
        }
        x += cw + sp;
        continue;
      }
      var j = i + offset;
      var changed = buildAll || j < 0 || sPrev.charAt(j) !== sTime.charAt(i);
      drawDigit(+sTime.charAt(i), j >= 0 ? digitAt(sPrev, j) : -1, x, y, pw, ph,
                changed ? frame : -1, i, theme().fg);
      x += dw + sp;
    }
    wipeBar(0, W, y, 11 * ph - 1, accent());
  }

  // ---- Weather art

  var CLEAR = 0, PARTLY = 1, CLOUD = 2, FOG = 3, RAIN = 4, SNOW = 5, STORM = 6, SHOWERS = 7;

  function category(code) {
    if (code <= 0) { return CLEAR; }
    if (code <= 2) { return PARTLY; }
    if (code === 3) { return CLOUD; }
    if (code === 45 || code === 48) { return FOG; }
    if (code >= 71 && code <= 77) { return SNOW; }
    if (code === 85 || code === 86) { return SNOW; }
    if (code >= 95) { return STORM; }
    if (code >= 80 && code <= 82) { return SHOWERS; }
    if (code >= 51) { return RAIN; }
    return CLOUD;
  }

  var ART_SUN = { w: 11, rows: [32,546,260,112,248,1787,248,112,260,546,32] };
  var ART_SUN_IN = { w: 11, rows: [0,0,292,112,248,508,248,112,292,0,0] };
  var ART_SUNS = { w: 7, rows: [8,34,28,93,28,34,8] };
  var ART_SUNS_IN = { w: 7, rows: [0,42,28,62,28,42,0] };
  var ART_MOON = { w: 11, rows: [192,384,896,1920,1920,1984,1984,2033,1022,508,248] };
  var ART_MOONS = { w: 7, rows: [16,48,112,112,120,62,28] };
  var ART_CLOUD = { w: 11, rows: [112,248,1020,2046,2047,2047,1022] };
  var ART_SMALL = { w: 9, rows: [56,124,254,511,254] };
  var ART_BACK = { w: 7, rows: [28,62,127,62] };
  var ART_FEST = { w: 6, rows: [12,30,63,30] };
  var ART_BOLT = { w: 5, rows: [3,6,15,6,12] };
  var ART_N = 11;
  var INK_NONE = 0, INK_SUN = 1, INK_MOON = 2, INK_CLOUD = 3, INK_BACK = 4, INK_WATER = 5, INK_WHITE = 6, INK_GREEN = 7,
      INK_RED = 8, INK_YELLOW = 9, INK_BROWN = 10;

  function put(g, x, y, ink) { if (x >= 0 && x < ART_N && y >= 0 && y < ART_N) { g[y][x] = ink; } }

  function clearRound(g, x, y) {
    for (var j = -1; j <= 1; j++) { for (var i = -1; i <= 1; i++) { put(g, x + i, y + j, INK_NONE); } }
  }

  function stamp(g, a, dx, dy, ink, keyline) {
    for (var pass = keyline ? 0 : 1; pass < 2; pass++) {
      for (var y = 0; y < a.rows.length; y++) {
        for (var x = 0; x < a.w; x++) {
          if (!(a.rows[y] & (1 << (a.w - 1 - x)))) { continue; }
          if (pass) { put(g, x + dx, y + dy, ink); } else { clearRound(g, x + dx, y + dy); }
        }
      }
    }
  }

  function star(g, x, y, i, t) {
    put(g, x, y, INK_WHITE);
    if (t && (div(t, 4) + i) % 3 === 1) { return; }
    put(g, x - 1, y, INK_WHITE);
    put(g, x + 1, y, INK_WHITE);
    put(g, x, y - 1, INK_WHITE);
    put(g, x, y + 1, INK_WHITE);
  }

  function drops(g, top, n, t) {
    for (var i = 0; i < n; i++) {
      for (var y = top; y < ART_N; y++) {
        if (t && (y - top - t + i * 2 + 640) % 4 === 3) { continue; }
        put(g, 3 * i + 3 - (y - top) - (n < 3 ? 1 : 0), y, INK_WATER);
      }
    }
  }

  function flakes(g, width, t) {
    for (var y = 8; y < ART_N; y++) {
      var first = (y - 8 - div(t, 2) + 640) % 2 ? 3 : 1;
      for (var x = first; x < width; x += 4) { put(g, x, y, INK_WHITE); }
    }
  }

  var TREE = ['..Y..', '..G..', '.GGG.', '.GRG.', 'GGGGG', 'GYGGG', '..B..'];

  function treeInk(c, i, t) {
    var swap = (div(t, 3) + i) & 1;
    if (c === 'G') { return INK_GREEN; }
    if (c === 'B') { return INK_BROWN; }
    if (c === 'R') { return swap ? INK_YELLOW : INK_RED; }
    if (c === 'Y') { return swap && i ? INK_RED : INK_YELLOW; }
    return INK_NONE;
  }

  function composeArt(g, cat, night, t) {
    var festive = theme().festive;
    var sway = div(t, 4) % 4;
    if (sway === 3) { sway = 1; }
    var pulse = div(t, 3) % 2;
    var body = night ? INK_MOON : INK_SUN;
    var smallBody = night ? ART_MOONS : pulse ? ART_SUNS_IN : ART_SUNS;
    var cloud = festive ? ART_FEST : ART_CLOUD;
    var lift = festive ? 1 : 0, streaks = festive ? 2 : 3;
    var x, y, i, j;

    if (cat === CLEAR) {
      if (festive) { stamp(g, smallBody, 0, 1, body, false); }
      else { stamp(g, night ? ART_MOON : pulse ? ART_SUN_IN : ART_SUN, 0, 0, body, false); }
      if (night) {
        star(g, festive ? 9 : 8, festive ? 1 : 2, 0, t);
      }
    } else if (cat === PARTLY) {
      stamp(g, smallBody, festive ? 0 : 4, 0, body, false);
      stamp(g, festive ? ART_FEST : ART_SMALL, festive ? div(sway, 2) : sway, 6, INK_CLOUD, true);
    } else if (cat === SHOWERS) {
      stamp(g, smallBody, festive ? 0 : 4, 0, body, false);
      stamp(g, cloud, 0, festive ? 4 : 2, INK_CLOUD, true);
      drops(g, festive ? 8 : 9, streaks, t);
    } else if (cat === CLOUD) {
      stamp(g, ART_BACK, (festive ? 2 : 4) - sway, 0, INK_BACK, false);
      stamp(g, cloud, 0, festive ? 2 : 3, INK_CLOUD, true);
    } else if (cat === FOG) {
      var HALF = [3, 5, 4, 3];
      for (i = 0; i < 4; i++) {
        var shift = t ? ((i & 1) ? sway - 1 : 1 - sway) : 0;
        for (x = 5 - HALF[i]; x <= 5 + HALF[i]; x++) { put(g, x + shift, 2 + 2 * i, INK_CLOUD); }
      }
    } else {
      stamp(g, cloud, 0, lift, INK_CLOUD, false);
      if (cat === RAIN) { drops(g, 8, streaks, t); }
      else if (cat === SNOW) { flakes(g, festive ? 6 : ART_N, t); }
      else if (div(t, 2) % 4 !== 1) { stamp(g, ART_BOLT, festive ? 0 : 3, 6, INK_SUN, false); }
    }

    if (!festive) { return; }
    if (cat !== SNOW) {
      for (y = 0; y < ART_N; y++) {
        for (x = 0; x < ART_N; x++) {
          var alone = true;
          for (j = -1; j <= 1; j++) {
            for (i = -1; i <= 1; i++) {
              if (x + i >= 0 && x + i < ART_N && y + j >= 0 && y + j < ART_N && g[y + j][x + i]) { alone = false; }
            }
          }
          if (alone && hash(x, (y - div(t, 2) + 640) % ART_N) % 7 === 0) { g[y][x] = INK_WHITE; }
        }
      }
    }
    for (var pass = 0; pass < 2; pass++) {
      for (y = 0; y < 7; y++) {
        for (x = 0; x < 5; x++) {
          var ink = treeInk(TREE[y].charAt(x), y, t);
          if (!ink) { continue; }
          if (pass) { put(g, 6 + x, 4 + y, ink); } else { clearRound(g, 6 + x, 4 + y); }
        }
      }
    }
  }

  function drawWeatherDots(x0, y0, pitch, code) {
    var th = theme(), g = [];
    for (var n = 0; n < ART_N; n++) { g.push([0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]); }
    composeArt(g, category(code & ~NIGHT), code & NIGHT, frame < 0 ? 0 : frame);
    var inks = [0, th.sun, th.moon, th.cloud, th.water,
                th.water, 0xFFFFFF, 0x00AA00, 0xFF0000, 0xFFFF00, 0xAA5500];
    for (var y = 0; y < ART_N; y++) {
      for (var x = 0; x < ART_N; x++) {
        if (g[y][x]) { roundDot(x0 + x * pitch, y0 + y * pitch, S.beads ? pitch : pitch - 1, pitch - 1, inks[g[y][x]]); }
      }
    }
  }

  function drawIcon(x, y, code, k, onSky) {
    var cat = category(code & ~NIGHT), night = code & NIGHT;
    var id = cat;   // the first eight icons are in category order
    if (night && cat === CLEAR) { id = 8; }
    if (night && cat === PARTLY) { id = 9; }
    if (night && cat === SHOWERS) { id = 10; }
    var th = theme(), icon = ICONS[id];
    var sky = (night && cat !== STORM) ? th.moon : th.sun;
    var cloud = th.cloud, water = th.water;
    if (light && !onSky) {
      var mono = S.theme === THEME_MONO;
      sky = mono ? 0x000000 : (night && cat !== STORM) ? 0x5500AA : 0xFF5500;
      cloud = 0x555555;
      water = mono ? 0x555555 : 0x0055AA;
    }
    for (var r = 0; r < ICON_H; r++) {
      for (var i = 0; i < ICON_W; i++) {
        var bit = 1 << (ICON_W - 1 - i);
        if (icon[1][r] & bit) { fill(x + i * k, y + r * k, k, k, cloud); }
        else if (icon[0][r] & bit) { fill(x + i * k, y + r * k, k, k, sky); }
        else if (icon[2][r] & bit) { fill(x + i * k, y + r * k, k, k, water); }
      }
    }
  }

  // ---- Data

  function hourAt(ahead) {
    var since = NOW - WX.base;
    var i = (since < 0 ? 0 : div(since, 3600)) + ahead;
    if (i >= HOURLY) { return null; }
    return { temp: WX.hourly[i * 2] - TEMP_BIAS, code: WX.hourly[i * 2 + 1] };
  }

  function currentWeather() {
    if (NOW - WX.fetched < 3600) { return { temp: WX.temp, code: WX.code }; }
    return hourAt(0);
  }

  function degrees(w) { return w ? '' + w.temp : '--'; }

  function hourLabel(ahead) {
    var h = new Date((NOW + ahead * 3600) * 1000).getHours();
    if (!S.h24) { h %= 12; if (h === 0) { h = 12; } }
    return h + 'H';
  }

  function pad(n) { return (n < 10 ? '0' : '') + n; }

  function formatClock(when) {
    var d = new Date(when * 1000), h = d.getHours();
    if (!S.h24) { h %= 12; if (h === 0) { h = 12; } }
    return h + ':' + pad(d.getMinutes());
  }

  // ---- Time left to the next sunrise or sunset

  function leftText() {
    for (var i = 0; i < 4; i++) {
      if (WX.sun[i] > NOW) {
        var left = WX.sun[i] - NOW, h = div(left, 3600) % 100, m = div(left % 3600, 60);
        return h ? h + 'H' + pad(m) : m + 'M';
      }
    }
    return '';
  }

  function drawLeft(y, label, value) {
    if (S.row !== ROW_SUN) { return; }
    var rest = leftText();
    var from = 6 + textWidth(label, 2), to = W - 4 - textWidth(value, 2);
    var h = rest.indexOf('H');
    if (h >= 0 && textWidth(rest, 2) > to - from - 8) { rest = rest.slice(0, h + 1); }
    text(div(from + to - textWidth(rest, 2), 2) + slide(W, 0), y, rest, 2, theme().dim);
  }

  // ---- The frame: header, separators, footer

  var HEADER_H = 23, FOOTER_Y = 203, COLUMNS_Y = 178, BOARD_FOOT = 191, SKY_END = 93;
  var boardFoot = BOARD_FOOT;   // lower when the departure board is tight

  function ruleH(x, y, w) { if (S.lines) { fill(x, y, w, 1, theme().rule); } }
  function ruleV(x, y, h) { if (S.lines) { fill(x, y, 1, h, theme().rule); } }
  function textRight(right, y, s, k, c) { text(right - textWidth(s, k), y, s, k, c); }
  function scrollOffset() { return slide(W, 0); }

  // The font has capitals without accents, so accented Latin letters lose theirs.
  function plainName(name) {
    var PLAIN = 'AAAAAAACEEEEIIIIDNOOOOO OUUUUY', out = '';
    for (var i = 0; i < name.length && out.length < 23; i++) {
      var code = name.charCodeAt(i), c = name.charAt(i);
      if (code >= 0xC0 && code <= 0xFF) { c = PLAIN.charAt(code & 31) || ' '; }
      else if (code >= 0x80) { continue; }
      else if (c >= 'a' && c <= 'z') { c = c.toUpperCase(); }
      out += c;
    }
    return out;
  }

  function drawHeader() {
    var d = new Date(NOW * 1000), off = scrollOffset();
    var date = ['SUN', 'MON', 'TUE', 'WED', 'THU', 'FRI', 'SAT'][d.getDay()] + ' ' + d.getDate();
    if (S.city) {
      var room = div(W - 8 - textWidth(date, 2) - 10 + 2, 12);
      textRight(W - 4 - off, 4, S.city.slice(0, Math.max(0, room)), 2, theme().dim);
    } else {
      date += ' ' + ['JAN', 'FEB', 'MAR', 'APR', 'MAY', 'JUN', 'JUL', 'AUG', 'SEP', 'OCT', 'NOV', 'DEC'][d.getMonth()];
    }
    text(4 - off, 4, date, 2, theme().fg);
    ruleH(0, HEADER_H - 1, W);
  }

  function rowName() { return S.row === ROW_STEPS ? 'STEPS' : S.row === ROW_HEART ? 'HEART' : S.row === ROW_DISTANCE ? 'KM' : S.row === ROW_RAIN ? 'RAIN' : S.row === ROW_UV ? 'UV' : S.row === ROW_AQI ? 'AQI' : S.row === ROW_WIND ? 'WIND' : S.row === ROW_GUSTS ? 'GUST' : 'BATTERY'; }
  // made-up readings for the preview
  function readingValue(row) {
    var wind = [12, 7, 3][S.windUnit], gusts = [31, 19, 9][S.windUnit];
    return row === ROW_RAIN ? '40%' : row === ROW_UV ? '3' : row === ROW_AQI ? '32' : String(row === ROW_WIND ? wind : gusts);
  }
  function extraValue() {
    if (S.row >= ROW_RAIN) { return readingValue(S.row); }
    return S.row === ROW_STEPS ? '6482' : S.row === ROW_HEART ? '64' : S.row === ROW_BATTERY ? '70%' : S.row === ROW_DISTANCE ? '4.8' : '--';
  }

  function nextSun() {
    for (var i = 0; i < 4; i++) {
      if (WX.sun[i] > NOW) { return { when: WX.sun[i], rising: !(i & 1) }; }
    }
    return null;
  }

  // The bottom row's label and value; for the sun, the next event.
  function footerText() {
    if (S.row !== ROW_SUN) { return [rowName(), extraValue()]; }
    var next = nextSun();
    return next ? [next.rising ? 'SUNRISE' : 'SUNSET', formatClock(next.when)] : ['SUNSET', '--'];
  }

  var ROW_ICONS = [
    [0x00, 0x60, 0x70, 0x7E, 0x7F, 0x7F],
    [0x00, 0x7E, 0x43, 0x5B, 0x43, 0x7E],
    [0x36, 0x7F, 0x7F, 0x3E, 0x1C, 0x08],
    [0x1C, 0x36, 0x36, 0x1C, 0x08, 0x08],
    [0x08, 0x08, 0x1C, 0x3E, 0x3E, 0x1C],
    [0x49, 0x1C, 0x7F, 0x1C, 0x49, 0x00],
    [0x03, 0x0F, 0x1E, 0x3E, 0x2C, 0x40],
    [0x0C, 0x02, 0x7C, 0x00, 0x7E, 0x01],
    [0x70, 0x7C, 0x7F, 0x7C, 0x40, 0x40]
  ];

  var SUN_ICONS = [
    [0x0204, 0x0884, 0x0704, 0x0F95, 0x0F8E, 0x1FC4],
    [0x0204, 0x088E, 0x0715, 0x0F84, 0x0F84, 0x1FC4]
  ];

  // the preview's wind blows to the north-east
  function rowGlyph(row) { return row === ROW_WIND ? [0x1F, 0x07, 0x0F, 0x1D, 0x38, 0x70] : ROW_ICONS[row - ROW_STEPS]; }

  function drawRowIcon(row, x, y, k, ink) {
    for (var r = 0; r < 6; r++) {
      for (var i = 0; i < 7; i++) {
        if (rowGlyph(row)[r] & (0x40 >> i)) { fill(x + i * k, y + r * k, k, k, ink); }
      }
    }
  }

  function drawThree(y, k) {
    var off = scrollOffset(), cw = div(W, 3), ty = y + div(7 * k - 14, 2);
    for (var i = 0; i < 3; i++) {
      var row = S.slots[i], value = readingValue(row);
      var x = i * cw + div(cw - (14 + 5 + textWidth(value, 2)), 2) + off;
      drawRowIcon(row, x, ty + 1, 2, outlookColour(row, parseInt(value, 10)));
      text(x + 19, ty, value, 2, theme().fg);
      if (i) { ruleV(i * cw - 1, k === 3 ? boardFoot + 1 : FOOTER_Y + 1, k === 3 ? H - boardFoot - 1 : H - FOOTER_Y - 1); }
    }
  }

  function outlookColour(row, v) {
    if (S.theme === THEME_MONO) { return theme().fg; }
    if (row === ROW_RAIN) {
      if (v < 20) { return light ? 0x55AAFF : 0xAAFFFF; }
      if (v < 50) { return light ? 0x0055AA : 0x55AAFF; }
      if (v < 80) { return 0x0055FF; }
      return light ? 0x0000AA : 0x5555FF;
    }
    var yellow = light ? 0xFFAA00 : 0xFFFF00;
    if (row === ROW_UV) { return v < 3 ? 0x00AA00 : v < 6 ? yellow : v < 8 ? 0xFF5500 : v < 11 ? 0xFF0000 : 0xAA00FF; }
    if (row === ROW_AQI) { return v < 20 ? 0x00AAFF : v < 40 ? 0x00AA00 : v < 60 ? yellow : v < 80 ? 0xFF0000 : v < 100 ? 0xAA0000 : 0xAA00FF; }
    var kmh = S.windUnit === 1 ? div(v * 161, 100) : S.windUnit === 2 ? div(v * 36, 10) : v;
    return kmh < 12 ? (light ? 0x55AAAA : 0xAAFFFF) : kmh < 20 ? (light ? 0x00AA55 : 0x55FFAA) : kmh < 29 ? 0x00AA00
      : kmh < 39 ? yellow : kmh < 50 ? 0xFF5500 : kmh < 62 ? 0xFF5555 : kmh < 89 ? 0xFF0000 : kmh < 118 ? 0xAA0055 : 0xAA00FF;
  }

  function drawRowValue(y, k) {
    if (S.row === ROW_THREE) { drawThree(y, k); return; }
    var sun = S.row === ROW_SUN, next = sun ? nextSun() : null;
    var th = theme(), id = sun ? 0 : S.row - ROW_STEPS, value = footerText()[1];
    var ink = S.theme === THEME_MONO ? th.fg
      : S.row >= ROW_RAIN ? outlookColour(S.row, parseInt(value, 10))
      : sun ? (light ? 0xFF5500 : 0xFFAA00)
      : S.row === ROW_HEART ? (light ? 0xAA0055 : 0xFF0055)
      : S.row === ROW_STEPS ? (light ? 0x00AA00 : 0x55FF55)
      : S.row === ROW_DISTANCE ? (light ? 0x5500AA : 0xAA55FF)
      : (light ? 0x0055AA : 0x55AAFF);
    var off = scrollOffset(), x = 4, iconY = y + div(7 * k - 6 * k, 2);
    var word = S.row === ROW_STEPS ? 'STEPS' : S.row === ROW_HEART ? 'BPM' : S.row === ROW_DISTANCE ? 'KM'
      : S.row === ROW_RAIN ? 'RAIN' : S.row === ROW_UV ? 'UV' : S.row === ROW_AQI ? 'AQI'
      : S.row === ROW_WIND || S.row === ROW_GUSTS ? ['KM/H', 'MPH', 'M/S'][S.windUnit] : next ? leftText() : '';
    var cols = sun ? 13 : 7, ik = sun ? 2 : k;
    if (sun) { iconY = y + div(7 * k - 6 * ik, 2); }
    if (S.rowStyle && S.row === ROW_DISTANCE) { value += word; }
    if (!S.rowStyle) {
      var need = cols * ik + 8 + textWidth(value, k);
      if (word && need + 8 + textWidth(word, 2) > W - 4) { word = ''; }
      x = div(W - (need + (word ? 8 + textWidth(word, 2) : 0)), 2);
    }
    for (var r = 0; r < 6; r++) {
      for (var i = 0; i < cols; i++) {
        var on = sun ? SUN_ICONS[next && next.rising ? 1 : 0][r] & (0x1000 >> i) : rowGlyph(S.row)[r] & (0x40 >> i);
        if (on) { fill(x + off + i * ik, iconY + r * ik, ik, ik, ink); }
      }
    }
    if (!S.rowStyle) {
      x += cols * ik + 8;
      text(x + off, y, value, k, th.fg);
      if (word) { text(x + off + textWidth(value, k) + 8, y + 7 * (k - 2), word, 2, th.dim); }
      return;
    }
    var n = parseInt(value, 10) || 0;
    var span = sunSpan(NOW);
    var share = sun ? (span && span.to > span.from ? div((NOW - span.from) * 100, span.to - span.from) : 0)
      : S.row === ROW_STEPS ? div(n * 100, S.stepGoal) : S.row === ROW_HEART ? div((n - 40) * 100, 140)
      : S.row === ROW_DISTANCE ? div(Math.round(parseFloat(value) * 1000) * 100, div(S.stepGoal * 3, 4)) : S.row === ROW_UV ? div(n * 100, 11)
      : S.row === ROW_WIND || S.row === ROW_GUSTS ? div(n * 100, [89, 55, 25][S.windUnit]) : n;
    textRight(W - 4 + off, y, value, k, th.fg);
    var from = x + cols * ik + 8, to = W - 4 - textWidth(value, k) - 8;
    var cells = div(to - from + 2, 7);
    var start = from + div(to - from - (cells * 7 - 2), 2);
    for (var c = 0; c < cells; c++) {
      roundDot(start + off + c * 7, y + div(7 * k - 5, 2), 5, 5, c * 100 < share * cells ? ink : light ? 0xAAAAAA : th.rule);
    }
  }

  function drawFooter() {
    ruleH(0, FOOTER_Y, W);
    drawRowValue(209, 2);
  }

  // ---- The sky

  var TWILIGHT = 2400, ARC_RX = 76;

  function inLightHours() {   // the light window may run past midnight
    var d = new Date(NOW * 1000), n = d.getHours() * 60 + d.getMinutes();
    return S.from <= S.to ? n >= S.from && n < S.to : n >= S.from || n < S.to;
  }

  function sunSpan() {
    if (!WX.sun[0]) { return null; }
    if (NOW < WX.sun[0]) { return { from: WX.sun[1] - 86400, to: WX.sun[0], night: true }; }
    for (var i = 0; i < 3; i++) {
      if (NOW < WX.sun[i + 1]) { return { from: WX.sun[i], to: WX.sun[i + 1], night: i === 1 }; }
    }
    return null;
  }

  function skyColour(now) {
    if (S.theme !== 0) { return theme().panel; }
    var span = sunSpan();
    var cat = now ? category(now.code & ~NIGHT) : CLEAR;
    var night = now ? !!(now.code & NIGHT) : !!(span && span.night);
    if (cat === RAIN || cat === SHOWERS || cat === STORM || cat === FOG) { return 0x555555; }
    if (cat === SNOW) { return 0x5555AA; }
    if (span && (NOW - span.from < TWILIGHT || span.to - NOW < TWILIGHT)) { return 0xAA5500; }
    if (night) { return 0x000055; }
    return cat === CLOUD ? 0x5555AA : 0x0055AA;
  }

  function inside(r, x, y) { return x >= r[0] && x < r[0] + r[2] && y >= r[1] && y < r[1] + r[3]; }

  function skyWeather(area, code, t, keep) {
    var cat = category(code & ~NIGHT);
    var stars = !!(code & NIGHT) && (cat === CLEAR || cat === PARTLY);
    var rain = cat === RAIN || cat === SHOWERS || cat === STORM;
    var snow = cat === SNOW || theme().festive;
    if (!stars && !rain && !snow) { return; }
    var n = stars ? 14 : cat === SHOWERS ? 12 : 24;
    for (var i = 0; i < n; i++) {
      if (stars && !snow && t && (i + div(t, 3)) % 4 === 0) { continue; }
      var x = area[0] + 2 + hash(i, 7) % (area[2] - 8);
      var y = area[1] + 2 + (hash(i, 9) + t * (rain ? 6 : snow ? 2 : 0)) % (area[3] - 9);
      var clear = true;
      for (var k = 0; k < keep.length; k++) {
        if (inside(keep[k], x, y) || inside(keep[k], x + 4, y + 6)) { clear = false; }
      }
      if (!clear) { continue; }
      if (rain) {
        fill(x + 2, y, 2, 3, theme().water);
        fill(x, y + 4, 2, 3, theme().water);
      } else {
        var size = stars && i % 3 === 0 ? 3 : 4;
        roundDot(x, y, size, size, 0xFFFFFF);
      }
    }
  }

  // ---- Classic

  function drawClassic() {
    var th = theme(), row = S.row !== ROW_OFF;
    var top = S.date ? HEADER_H : 0, bottom = row ? FOOTER_Y : H;
    var ph = S.date && row ? 7 : 8;
    var clockY = top + 5, split = clockY + 11 * ph + 4;
    var room = bottom - split - 1;
    var now = currentWeather();
    var sky = [0, split + 1, 84, room];
    fill(sky[0], sky[1], sky[2], sky[3], skyColour(now));
    if (now) {
      var pitch = div(Math.min(room, 84), ART_N);
      var ax = div(84 - ART_N * pitch + 1, 2), ay = split + 1 + div(room - ART_N * pitch + 1, 2);
      if ((now.code & NIGHT) && category(now.code & ~NIGHT) === CLEAR) {
        skyWeather(sky, now.code, frame < 0 ? 0 : frame,
                   [[ax - 2, ay - 2, ART_N * pitch + 4, ART_N * pitch + 4]]);
      }
      drawWeatherDots(ax, ay, pitch, now.code);
    } else {
      text(div(84 - textWidth('--', 3), 2), split + 1 + div(room - 21, 2), '--', 3, 0xAAAAAA);
    }
    var rows = 1 + (S.hours === 1 ? 1 : 2), rh = div(room, rows);
    for (var i = 0; i < rows; i++) {
      var w = i ? hourAt(i) : now;
      var y = split + 1 + i * rh, mid = y + div(rh, 2);
      var move = i ? slide(W - 82, 2 * i) : 0;
      var buf = degrees(w);
      var k = i ? 3 : 4;
      if (textWidth(buf, k) > (i ? 48 : 60)) { k--; }
      text(87 + move, mid - 7, i ? hourLabel(i) : 'NOW', 2, i ? th.dim : th.fg);
      if (i && w) { drawIcon(124 + move, mid - 9, w.code, 2, false); }
      textRight(W - 3 + move, mid - div(7 * k, 2), buf, k, w ? tempColor(w.temp) : th.dim);
      if (i) { ruleH(85, y, W - 85); }
    }
    ruleH(0, split, W);
    ruleV(84, split, bottom - split);
    if (row) { drawFooter(); }
    if (S.date) { drawHeader(); }
    drawClock(clockY, 6, ph);
  }

  // ---- Sun path

  function drawTree(x, bottom, t) {
    var inks = [0x00AA00, 0xAA5500, 0xFF0000, 0xFFFF00];
    for (var r = 0; r < 7; r++) {
      for (var i = 0; i < 5; i++) {
        var ink = treeInk(TREE[r].charAt(i), r, t);
        if (!ink) { continue; }
        var c = ink === INK_GREEN ? 0 : ink === INK_BROWN ? 1 : ink === INK_RED ? 2 : 3;
        roundDot(x - 8 + i * 4, bottom - 28 + r * 4, 4, 4, inks[c]);
      }
    }
  }

  // the watch's fixed-point sine, rounded the same way
  function arcPoint(share, base, ry) {
    var a = 0x8000 - div(0x8000 * share, 100);
    var cos = Math.round(Math.cos(a * 2 * Math.PI / 0x10000) * 0xFFFF);
    var sin = Math.round(Math.sin(a * 2 * Math.PI / 0x10000) * 0xFFFF);
    return [100 + div(cos * ARC_RX, 0xFFFF), base - div(sin * ry, 0xFFFF)];
  }

  function drawBody(cx, cy, night, t) {
    var th = theme(), pulse = div(t, 3) % 2;
    for (var j = -12; j <= 12; j++) {
      for (var i = -12; i <= 12; i++) {
        var r2 = i * i + j * j;
        var small = S.date;
        if (night) {
          if (r2 <= 56 && (i - 4) * (i - 4) + (j + 3) * (j + 3) > 42) { fill(cx + i, cy + j, 1, 1, th.moon); }
        } else {
          var ray = r2 >= (small ? 36 + pulse * 13 : 64 + pulse * 17) && r2 <= (small ? 50 + pulse * 15 : 110 + pulse * 26) && (i === 0 || j === 0 || Math.abs(i) === Math.abs(j));
          if (r2 <= (small ? 20 : 36) || ray) { fill(cx + i, cy + j, 1, 1, th.sun); }
        }
      }
    }
  }

  function drawSunPath() {
    var span = sunSpan(), now = currentWeather(), t = frame < 0 ? 0 : frame, th = theme();
    var ink = light ? 0xFFFFFF : th.fg;
    var lit = span && span.night ? th.moon : th.sun;
    var top = S.date ? HEADER_H : 0;
    var times = S.row !== ROW_OFF;
    var base = times ? 69 : 84, ry = base - top - 8;
    var k = S.date ? 3 : 4, iconK = S.date ? 2 : 3;
    var buf = degrees(now);
    var icon = now && category(now.code & ~NIGHT) !== CLEAR;   // the arc already shows a clear sky
    var iconW = icon ? ICON_W * iconK + 6 : 0;
    var x = div(W - iconW - textWidth(buf, k), 2);
    var y = base - 7 * k - 1;

    fill(0, top, W, SKY_END - top, skyColour(now));
    var share = span && span.to > span.from ? div((NOW - span.from) * 100, span.to - span.from) : 0;
    var body = span ? arcPoint(share, base, ry) : [0, 0];
    if (now) {
      skyWeather([0, top, W, SKY_END - top], now.code, t,
                 [[x - 4, y - 4, iconW + textWidth(buf, k) + 8, 7 * k + 8],
                  [0, times ? 72 : SKY_END, W, 18],
                  [body[0] - 10, body[1] - 10, 20, 20]]);
    }
    for (var i = 0; i <= 100; i += 4) {
      var p = arcPoint(i, base, ry);
      roundDot(p[0] - 2, p[1] - 2, 4, 4, (span && i <= share) ? lit : 0xAAAAAA);
    }
    if (icon) { drawIcon(x, y + div(7 * k - ICON_H * iconK, 2), now.code, iconK, true); }
    text(x + iconW, y, buf, k, ink);
    if (th.festive && x >= 48 && (!span || share > 30)) { drawTree(34, base, t); }
    if (span) { drawBody(body[0], body[1], span.night, t); }
    if (times) {
      var from = span ? formatClock(span.from) : '--', to = span ? formatClock(span.to) : '--';
      var rest = span ? leftText() : '';
      text(4, 75, from, 2, ink);
      textRight(W - 4, 75, to, 2, ink);
      text(div(W - textWidth(rest, 2), 2), 75, rest, 2, 0xAAAAAA);
    }
    ruleH(0, SKY_END, W);
  }

  // ---- Columns

  function drawColumns(top, extra) {
    var th = theme(), hours = S.hours;
    if (extra && hours > 2) { hours = 2; }
    var n = hours + (extra ? 1 : 0);
    var cw = div(W, n);
    var dy, buf, label;
    ruleH(0, top, W);
    if (extra && S.row === ROW_THREE) {
      for (var j = 0; j < 3; j++) {
        var cx = j * div(W, 3), drop = slide(60, 2 * j), row = S.slots[j], v = readingValue(row);
        if (j) { ruleV(cx - 1, top, 50); }
        drawRowIcon(row, cx + div(div(W, 3) - 21, 2), top + 6 + drop, 3, outlookColour(row, parseInt(v, 10)));
        text(cx + div(div(W, 3) - textWidth(v, 3), 2), top + 27 + drop, v, 3, theme().fg);
      }
      return;
    }
    if (n === 1) {
      var one = hourAt(1);
      dy = slide(60, 0);
      buf = degrees(one);
      label = hourLabel(1);
      var lead = textWidth(label, 2) + 10 + (one ? ICON_W * 3 + 12 : 0);
      var big = lead + textWidth(buf, 5) > W - 8 ? 4 : 5;
      var left = div(W - lead - textWidth(buf, big), 2);
      text(left, top + 18 + dy, label, 2, th.dim);
      if (one) { drawIcon(left + textWidth(label, 2) + 10, top + 12 + dy, one.code, 3, false); }
      text(left + lead, top + 26 - div(7 * big, 2) + dy, buf, big, one ? tempColor(one.temp) : th.dim);
      return;
    }
    for (var i = 0; i < n; i++) {
      var x = i * cw;
      dy = slide(60, 2 * i);
      var hour = i < hours;
      var w = hour ? hourAt(i + 1) : null;
      if (i) { ruleV(x - 1, top, 50); }
      if (hour) {
        text(x + 2, top + 7 + dy, hourLabel(i + 1), 2, th.dim);
        if (w) { drawIcon(x + cw - 26, top + 5 + dy, w.code, 2, false); }
        buf = degrees(w);
      } else {
        label = S.row === ROW_BATTERY ? 'BATT' : rowName();
        text(x + div(cw - textWidth(label, 2), 2), top + 7 + dy, label, 2, th.dim);
        buf = extraValue();
      }
      var k = textWidth(buf, 3) > cw - 4 ? 2 : 3;
      text(x + div(cw - textWidth(buf, k), 2), top + (k === 3 ? 26 : 30) + dy, buf, k,
           !hour ? th.fg : w ? tempColor(w.temp) : th.dim);
    }
  }

  function drawSun() {
    drawSunPath();
    if (S.date) { drawHeader(); }
    drawColumns(COLUMNS_Y, S.row >= ROW_STEPS);
    drawClock(98, 6, 7);
  }

  // ---- Ramp

  function drawRamp() {
    var th = theme(), n = S.hours + 1;
    var at = [currentWeather()], i;
    for (i = 1; i < n; i++) { at.push(hourAt(i)); }
    var lo = 1000, hi = -1000;
    at.forEach(function (w) {
      if (!w) { return; }
      lo = Math.min(lo, w.temp);
      hi = Math.max(hi, w.temp);
    });
    var span = hi - lo < 8 ? 8 : hi - lo;
    var row = S.row !== ROW_OFF;
    var top = S.date ? HEADER_H : 0, bottom = row ? FOOTER_Y : H;
    var ph = S.date ? 7 : 8;
    var clockY = top + 5, split = clockY + 11 * ph + 4;
    var step = S.beads ? 7 : 6;
    var base = bottom - 20, most = div(base - (split + 41), step);
    if (most < 2) { most = 2; }
    var cw = div(W, n);
    for (i = 0; i < n; i++) {
      var w = at[i], x = i * cw, mid = x + div(cw, 2);
      var buf = degrees(w);
      if (w) { drawIcon(mid - ICON_W, split + 5, w.code, 2, false); }
      text(mid - div(textWidth(buf, 2), 2), split + 25, buf, 2, w ? tempColor(w.temp) : th.dim);
      var rows = w ? 2 + div((w.temp - lo) * (most - 2), span) : 1;
      rows -= slide(rows, 2 * i);
      var cells = n === 2 ? 8 : div(cw - 6, 6), bx = mid - cells * 3;
      for (var r = 0; r < rows; r++) {
        var under = rows - 1 - r;
        var dot = !w ? th.rule : S.theme === THEME_MONO ? th.temp
          : rampColour(celsius(w.temp) - (under < 3 ? 2 * under : 6));
        if (w && !under) { dot = tempColor(w.temp); }
        for (var col = 0; col < cells; col++) { roundDot(bx + col * 6, base - (r + 1) * step, 5, step - 1, dot); }
      }
      var label = i ? hourLabel(i) : 'NOW';
      text(mid - div(textWidth(label, 2), 2), bottom - 17, label, 2, i ? th.dim : th.fg);
      if (i) { ruleV(x - 1, split, bottom - split); }
    }
    ruleH(0, split, W);
    if (row) { drawFooter(); }
    if (S.date) { drawHeader(); }
    drawClock(clockY, 6, ph);
  }

  // ---- Departure board

  function drawBoard() {
    var th = theme(), row = S.row !== ROW_OFF;
    var top = S.date ? HEADER_H : 0, bottom = row ? BOARD_FOOT : H;
    var ph = S.date ? 7 : 8;
    var clockY = top + 5, split = clockY + 11 * ph + 4;
    var room = bottom - split - 1;
    var rows = 1 + S.hours;
    // Three hours and the bottom row do not fit at the usual spacing, as on the watch.
    var tight = row && S.hours === 3 && div(room, 26) < rows;
    if (rows > div(room, 26) && !tight) { rows = div(room, 26); }
    var rh = div(room, rows), first = split + 1, drop = 0, valueY = 200;
    boardFoot = BOARD_FOOT;
    if (tight) {
      clockY = top + 3;
      split = clockY + 11 * ph + 2;
      rh = 24;
      first = split;
      drop = 2;
      boardFoot = split + rows * rh;
      valueY = boardFoot + 1 + div(H - boardFoot - 1 - 21, 2);
    }
    for (var i = 0; i < rows; i++) {
      var w = i ? hourAt(i) : currentWeather();
      var y = first + i * rh, ty = y + (tight ? drop : div(rh - 21, 2));
      var move = slide(W, 2 * i);
      var label = 'NOW';
      if (i) {
        var hour = new Date((NOW + i * 3600) * 1000).getHours();
        if (!S.h24) { hour %= 12; if (hour === 0) { hour = 12; } }
        label = hour + ':00';
        ruleH(0, y, W);
      }
      text(4 + move, ty, label, 3, i ? th.dim : th.fg);
      if (w) { drawIcon(106 + move, ty + 1, w.code, 2, false); }
      textRight(W - 4 + move, ty, degrees(w), 3, w ? tempColor(w.temp) : th.dim);
    }
    ruleH(0, split, W);
    if (row) {
      ruleH(0, boardFoot, W);
      drawRowValue(valueY, 3);
    }
    if (S.date) { drawHeader(); }
    drawClock(clockY, 6, ph);
  }

  // ---- Weather station

  function drawSunBar() {
    var th = theme(), span = sunSpan();
    var from = span ? formatClock(span.from) : '--', to = span ? formatClock(span.to) : '--';
    var share = span && span.to > span.from ? div((NOW - span.from) * 100, span.to - span.from) : 0;
    ruleH(0, FOOTER_Y, W);
    text(4, 209, from, 2, th.fg);
    textRight(W - 4, 209, to, 2, th.fg);
    var a = 12 + textWidth(from, 2), b = W - 12 - textWidth(to, 2);
    var cells = div(b - a + 2, 7), x = a + div(b - a + 2 - cells * 7, 2);
    var night = !!(span && span.night);
    var lit = light ? (S.theme === THEME_MONO ? 0x000000 : night ? 0x5500AA : 0xFF5500) : night ? th.moon : th.sun;
    for (var i = 0; i < cells; i++) { roundDot(x + i * 7, 213, 5, 5, i * 100 < share * cells ? lit : light ? 0xAAAAAA : th.rule); }
  }

  function drawStation() {
    var th = theme(), row = S.row !== ROW_OFF;
    var top = S.date ? HEADER_H : 0;
    var columns = row ? 153 : 178;
    var ph = row ? 7 : 8;
    var clockY = columns - 11 * ph - 3, split = clockY - 5;
    var mid = div(top + split, 2);
    var now = currentWeather(), buf = degrees(now);
    if (S.stationSky) {   // the same block colour and night stars as Classic
      var sky = [0, top, 72, split - top];
      fill(sky[0], sky[1], sky[2], sky[3], skyColour(now));
      if (now && (now.code & NIGHT) && category(now.code & ~NIGHT) === CLEAR) {
        skyWeather(sky, now.code, frame < 0 ? 0 : frame, [[16, mid - 15, 40, 31]]);
      }
    }
    if (now) { drawIcon(18, mid - 13, now.code, 3, !!S.stationSky && S.theme === 0); }
    ruleV(72, top, split - top);
    text(136 - div(textWidth(buf, 5), 2), mid - 17, buf, 5, now ? tempColor(now.temp) : th.dim);
    ruleH(0, split, W);
    drawColumns(columns, false);
    if (S.row === ROW_SUN) { drawSunBar(); }
    else if (row) { drawFooter(); }
    if (S.date) { drawHeader(); }
    drawClock(clockY, 6, ph);
  }

  // One screen. `state` = { settings, weather, now, frame, buildAll, time, prev }.
  function render(state) {
    S = state.settings;
    WX = state.weather;
    NOW = state.now;
    frame = state.frame;
    buildAll = state.buildAll;
    sTime = state.time;
    sPrev = state.prev;
    var span = sunSpan();
    light = S.mode === 1 || (S.mode === 0 && !!span && !span.night) || (S.mode === 3 && inLightHours());
    fill(0, 0, W, H, theme().bg);
    if (S.layout === LAYOUT_SUN) { drawSun(); }
    else if (S.layout === LAYOUT_RAMP) { drawRamp(); }
    else if (S.layout === LAYOUT_BOARD) { drawBoard(); }
    else if (S.layout === LAYOUT_STATION) { drawStation(); }
    else { drawClassic(); }
    return px;
  }

  // ---- The preview on the page

  // Made-up weather for the current hour: the preview needs no network.
  function sample(now, fahrenheit) {
    var day = new Date(now * 1000);
    function at(h) { return Math.floor(new Date(day.getFullYear(), day.getMonth(), day.getDate(), h).getTime() / 1000); }
    var sun = [at(8), at(18), at(8) + 86400, at(18) + 86400];
    var night = now < sun[0] || now >= sun[1] ? NIGHT : 0;
    function temp(c) { return fahrenheit ? Math.round(c * 9 / 5 + 32) : c; }
    var temps = [14, 16, 18, 19, 18, 16, 15, 14], codes = [2, 0, 2, 80, 61, 3, 2, 0];
    var hourly = [];
    for (var i = 0; i < HOURLY; i++) { hourly.push(temp(temps[i]) + TEMP_BIAS, codes[i] | night); }
    return { fetched: now, base: now - 60, sun: sun, temp: temp(14), code: 2 | night,
             fahrenheit: fahrenheit, hourly: hourly };
  }

  function timeText(when, h24) {
    var d = new Date(when * 1000), h = d.getHours();
    if (h24) { return pad(h) + ':' + pad(d.getMinutes()); }
    h %= 12;
    return (h || 12) + ':' + pad(d.getMinutes());
  }

  window.auraRender = render;   // the tests compare this with the watch code

  clayConfig.on(clayConfig.EVENTS.AFTER_BUILD, function () {
    var canvas = document.createElement('canvas');
    canvas.width = W;
    canvas.height = H;
    canvas.style.cssText = 'display:block;margin:0 auto;width:200px;height:228px;border-radius:10px;' +
      'border:5px solid #2a3340;background:#000;cursor:pointer;';
    var box = document.createElement('div');
    box.id = 'aura-preview';
    box.style.cssText = 'position:-webkit-sticky;position:sticky;top:0;z-index:10;padding:10px 0 6px;' +
      'text-align:center;background:#0e1116;';
    box.appendChild(canvas);
    var hint = document.createElement('div');
    hint.textContent = 'Preview with sample weather. Tap to animate.';
    hint.style.cssText = 'margin-top:4px;font-size:11px;color:#8aa0b6;';
    box.appendChild(hint);
    var head = document.getElementById('aura-hd');
    var parent = head ? head.parentNode : document.body;
    parent.insertBefore(box, head ? head.nextSibling : parent.firstChild);

    var saved = clayConfig.getItemByMessageKey('LAYOUT');
    if (saved && (+saved.get() === 2 || +saved.get() === 4)) { saved.set('1'); }

    var context = canvas.getContext && canvas.getContext('2d');
    var timer = null;
    var h24 = !/AM|PM/i.test(new Date(2000, 0, 1, 15).toLocaleTimeString());

    function clock(key, fallback) {   // "HH:MM" as minutes after midnight
      var item = clayConfig.getItemByMessageKey(key);
      var m = /^(\d+):(\d+)/.exec((item && item.get()) || '');
      return m ? +m[1] * 60 + +m[2] : fallback;
    }

    function value(key, fallback) {
      var item = clayConfig.getItemByMessageKey(key);
      var v = item ? item.get() : undefined;
      return v === undefined || v === '' ? fallback : +v;
    }

    function settings() {
      var gps = clayConfig.getItemByMessageKey('USE_GPS'), city = clayConfig.getItemByMessageKey('CITY');
      return { city: gps && !gps.get() && city ? plainName(String(city.get() || '')) : '',
               lines: value('LINES', 1), stationSky: value('STATION_SKY', 0), windUnit: value('WIND_UNIT', 0), slots: [value('SLOT1', 6) || 6, value('SLOT2', 9) || 9, value('SLOT3', 7) || 7], rowStyle: value('ROW_STYLE', 0), stepGoal: value('STEP_GOAL', 0) > 0 ? Math.min(60000, Math.max(1000, value('STEP_GOAL', 0))) : 10000,
               mode: value('MODE', 0), from: clock('LIGHT_FROM', 360), to: clock('DARK_FROM', 1380), animate: value('ANIMATE', 1), hours: value('HOURS', 3), row: value('ROW', 1),
               theme: value('THEME', 0), accent: value('ACCENT', -1),
               date: value('SHOW_DATE', 1), layout: value('LAYOUT', 5), beads: value('BEADS', 0),
               clockfx: value('CLOCK_FX', 5), h24: h24 };
    }

    function paint(step) {
      var now = Math.floor(Date.now() / 1000);
      var s = settings();
      var time = timeText(now, h24);
      var screen = render({ settings: s, weather: sample(now, !!value('UNITS', 0)), now: now,
                            frame: step, buildAll: step >= 0, time: time,
                            prev: step >= 0 ? timeText(now - 60, h24) : time });
      if (!context) { return; }
      var image = context.createImageData(W, H);
      for (var i = 0; i < W * H; i++) {
        var c = screen[i];
        var n = (((c >> 22) & 3) * 16 + ((c >> 14) & 3) * 4 + ((c >> 6) & 3)) * 6;
        image.data[i * 4] = parseInt(SCREEN.substr(n, 2), 16);
        image.data[i * 4 + 1] = parseInt(SCREEN.substr(n + 2, 2), 16);
        image.data[i * 4 + 2] = parseInt(SCREEN.substr(n + 4, 2), 16);
        image.data[i * 4 + 3] = 255;
      }
      context.putImageData(image, 0, 0);
    }

    function stop() {
      if (timer) { clearInterval(timer); timer = null; }
    }

    function play() {
      stop();
      if (!value('ANIMATE', 1)) { paint(-1); return; }
      var step = 0;
      paint(0);
      timer = setInterval(function () {
        step++;
        if (step >= FRAMES) { stop(); paint(-1); return; }
        paint(step);
      }, FRAME_MS);
    }

    canvas.onclick = play;
    ['THEME', 'ACCENT', 'SHOW_DATE', 'MODE', 'LIGHT_FROM', 'DARK_FROM', 'LINES', 'STATION_SKY', 'ROW_STYLE', 'STEP_GOAL', 'BEADS', 'HOURS', 'ROW', 'UNITS', 'CITY', 'USE_GPS', 'SLOT1', 'SLOT2', 'SLOT3', 'WIND_UNIT'].forEach(function (key) {
      var item = clayConfig.getItemByMessageKey(key);
      if (item) { item.on('change', function () { stop(); paint(-1); }); }
    });
    // these change how it moves, so show it moving
    ['LAYOUT', 'CLOCK_FX', 'ANIMATE'].forEach(function (key) {
      var item = clayConfig.getItemByMessageKey(key);
      if (item) { item.on('change', play); }
    });
    paint(-1);
  });
};
