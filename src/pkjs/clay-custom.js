// Runs on the generated settings page (Clay injects it with toString, so it must
// be fully self-contained): the Aura header and styling, a worldwide city
// typeahead and a live preview of the face. The preview is a JavaScript copy of
// the drawing code in src/c/aura-pixel.c: change both together.
module.exports = function clayCustom() {
  var clayConfig = this;
  var css = [
    'body{background:#0e1116;color:#e6edf3;}',
    '#aura-hd{padding:26px 16px 20px;text-align:center;',
      'background:linear-gradient(160deg,#20344f,#0e1116);}',
    '#aura-hd .wm{font-size:30px;font-weight:700;letter-spacing:9px;color:#fff;}',
    '#aura-hd .sub{margin-top:6px;font-size:12px;letter-spacing:2px;',
      'color:#8aa0b6;text-transform:uppercase;}',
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
    hd.innerHTML = '<div class="wm">AURA</div><div class="sub">Pixel watchface</div>';
    document.body.insertBefore(hd, document.body.firstChild);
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
  var FONT = {"A":[14,17,17,31,17,17,17],"B":[30,17,17,30,17,17,30],"C":[14,17,16,16,16,17,14],"D":[30,17,17,17,17,17,30],"E":[31,16,16,30,16,16,31],"F":[31,16,16,30,16,16,16],"G":[14,17,16,23,17,17,15],"H":[17,17,17,31,17,17,17],"I":[14,4,4,4,4,4,14],"J":[7,2,2,2,2,18,12],"K":[17,18,20,24,20,18,17],"L":[16,16,16,16,16,16,31],"M":[17,27,21,21,17,17,17],"N":[17,25,21,19,17,17,17],"O":[14,17,17,17,17,17,14],"P":[30,17,17,30,16,16,16],"Q":[14,17,17,17,21,18,13],"R":[30,17,17,30,20,18,17],"S":[15,16,16,14,1,1,30],"T":[31,4,4,4,4,4,4],"U":[17,17,17,17,17,17,14],"V":[17,17,17,17,17,10,4],"W":[17,17,17,21,21,21,10],"X":[17,17,10,4,10,17,17],"Y":[17,17,10,4,4,4,4],"Z":[31,1,2,4,8,16,31],"0":[14,17,19,21,25,17,14],"1":[4,12,4,4,4,4,14],"2":[14,17,1,6,8,16,31],"3":[30,1,1,14,1,1,30],"4":[2,6,10,18,31,2,2],"5":[31,16,30,1,1,17,14],"6":[6,8,16,30,17,17,14],"7":[31,1,2,4,8,8,8],"8":[14,17,17,14,17,17,14],"9":[14,17,17,15,1,2,12]," ":[0,0,0,0,0,0,0],":":[0,4,4,0,4,4,0],"%":[25,26,2,4,8,11,19],"+":[0,4,4,31,4,4,0],"-":[0,0,0,31,0,0,0],".":[0,0,0,0,0,12,12],"/":[1,2,2,4,8,8,16],"\u00b0":[12,18,18,12,0,0,0]};
  var DIGITS = [[62,127,99,99,99,99,99,99,99,127,62],[12,28,60,12,12,12,12,12,12,63,63],[62,127,99,3,7,14,28,56,112,127,127],[126,127,3,3,62,62,3,3,3,127,126],[6,14,30,54,102,102,127,127,6,6,6],[127,127,96,96,126,127,3,3,99,127,62],[62,127,96,96,126,127,99,99,99,127,62],[127,127,3,7,6,14,12,28,24,24,24],[62,127,99,99,62,62,99,99,99,127,62],[62,127,99,99,99,127,63,3,3,127,62]];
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
    [0x000000, 0xFFFFFF, 0xAAAAAA, 0x555555, 0xFFFFFF, 0x000000, 0xFFFFFF, 0xAAAAAA, 0xAAAAAA, 0xFFFFFF, 0xFFFFFF, 0],
    [0xFFFFFF, 0x000000, 0x555555, 0xAAAAAA, 0xFF5500, 0x0000AA, 0xFFFF00, 0xFFFFFF, 0x55AAFF, 0x5555AA, 0x000000, 0]
  ].map(function (t) {
    return { bg: t[0], fg: t[1], dim: t[2], rule: t[3], accent: t[4], panel: t[5], sun: t[6],
             cloud: t[7], water: t[8], moon: t[9], temp: t[10], festive: !!t[11] };
  });
  var ACCENT = [0xFF5555, 0xFF5500, 0xFFAA00, 0xAAFF00, 0x00AA55, 0x00FFFF, 0x55AAFF, 0xAA55FF, 0xFF00AA, 0xFFAAFF];

  var THEME_MONO = 5, THEME_PAPER = 6;
  var NIGHT = 0x80, TEMP_BIAS = 100, HOURLY = 8;
  var FRAMES = 28, BUILD_FRAMES = 8, SCROLL_FRAMES = 10, CLOCK_FRAMES = 10, FRAME_MS = 90;
  var W = 200, H = 228, SKY_H = 88, SIDE_W = 72, ICON_W = 12, ICON_H = 9;
  var LAYOUT_SUN = 1, LAYOUT_SKY = 2, LAYOUT_RAMP = 3, LAYOUT_STACK = 4;
  var ROW_OFF = 0, ROW_SUN = 1, ROW_STEPS = 2, ROW_BATTERY = 3, ROW_HEART = 4;
  var FX_ASSEMBLE = 0, FX_DROP = 1, FX_ROLL = 2, FX_WIPE = 3, FX_MIX = 4, FX_BOARD = 5;
  var BOARD_FRAMES = 21;

  var px = new Array(W * H);
  // Settings, weather, the moment shown and the burst frame (-1 at rest).
  var S, WX, NOW, frame = -1, buildAll = false, saver = false, sTime = '', sPrev = '';

  function div(a, b) { return (a / b) | 0; }   // C integer division
  function theme() { return THEMES[S.theme]; }
  var UPTO = [-6, -1, 2, 5, 8, 11, 14, 17, 20, 23, 26, 30, 35];
  var RAMP = [0xAA00FF, 0xAA55FF, 0x5555FF, 0x0055FF, 0x00AAFF, 0x00FFFF, 0x00FFAA,
              0x55FF55, 0xAAFF00, 0xFFFF00, 0xFFAA00, 0xFF5500, 0xFF0000, 0xFF0000];
  var PAPER_RAMP = [0xAA00FF, 0x5500AA, 0x0000AA, 0x0000FF, 0x0055AA, 0x005555, 0x005555,
                    0x005500, 0x555500, 0xAA5500, 0xAA5500, 0xFF0000, 0xAA0000, 0x550000];
  function rampColour(t) {
    var i = 0;
    while (i < 13 && t >= UPTO[i]) { i++; }
    return S.theme === 6 ? PAPER_RAMP[i] : RAMP[i];
  }
  function celsius(t) { return WX.fahrenheit ? div((t - 32) * 5, 9) : t; }
  function tempColor(t) { return theme().temp ? theme().temp : rampColour(celsius(t)); }

  function accent() {
    if (S.accent >= 0) { return ACCENT[S.accent]; }
    var now = S.theme === 0 ? currentWeather() : null;
    return now ? tempColor(now.temp) : theme().accent;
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

  function text(x, y, s, k, c) {
    for (var n = 0; n < s.length; n++, x += 6 * k) {
      var g = FONT[s.charAt(n)];
      if (!g) { continue; }
      for (var row = 0; row < 7; row++) {
        for (var col = 0; col < 5; col++) {
          if (g[row] & (16 >> col)) { fill(x + col * k, y + row * k, k, k, c); }
        }
      }
    }
  }

  function textRight(right, y, s, k, c) { text(right - textWidth(s, k), y, s, k, c); }

  function hash(a, b) {
    return ((Math.imul(a * 73 + 11, 2654435761 | 0) ^ Math.imul(b * 151 + 7, 40503)) >>> 7) & 0x7FFF;
  }

  function slide(distance, delay) {
    if (sceneFrame() < 0) { return 0; }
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
    fill(x + 1, y, w - 2, h, c);
    fill(x, y + 1, w, h - 2, c);
  }

  function drawBoardDigit(d, x, y, pw, ph, build, seed, colour) {
    for (var row = 0; row < 11; row++) {
      for (var col = 0; col < 7; col++) {
        var cell = seed * 100 + row * 7 + col;
        var on = build < 5 + 2 * seed + hash(cell, 1) % 8 ? hash(cell, build + 2) % 2 : DIGITS[d][row] & (64 >> col);
        if (on) { roundDot(x + col * pw, y + row * ph, pw - 1, ph - 1, colour); }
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
        roundDot(dot, y + at * ph, pw - 1, ph - 1, colour);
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
        roundDot(x + col * pw + dx, y + row * ph + dy, pw - 1, ph - 1, colour);
      }
    }
  }

  function sceneFrame() { return saver ? -1 : frame; }

  function wipeBar(x, w, y, h, colour) {
    if (clockFx() !== FX_WIPE || saver || frame < 0 || frame >= CLOCK_FRAMES) { return; }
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
    composeArt(g, category(code & ~NIGHT), code & NIGHT, sceneFrame() < 0 ? 0 : sceneFrame());
    var inks = [0, th.sun, th.fg === 0 ? 0xFFFFAA : th.moon, th.cloud, th.water,
                th.water, 0xFFFFFF, 0x00AA00, 0xFF0000, 0xFFFF00, 0xAA5500];
    if (S.theme === THEME_PAPER) { inks[INK_BACK] = inks[INK_WATER] = 0xAAFFFF; }
    for (var y = 0; y < ART_N; y++) {
      for (var x = 0; x < ART_N; x++) {
        if (g[y][x]) { roundDot(x0 + x * pitch, y0 + y * pitch, pitch - 1, pitch - 1, inks[g[y][x]]); }
      }
    }
  }

  function drawArt(bx, by, bw, bh, code) {
    fillRound(bx, by, bw, bh, 6, theme().panel);
    var pitch = div(Math.min(bw, bh), ART_N);
    drawWeatherDots(bx + div(bw - ART_N * pitch + 1, 2), by + div(bh - ART_N * pitch + 1, 2), pitch, code);
  }

  function drawIcon(x, y, code, k) {
    var cat = category(code & ~NIGHT), night = code & NIGHT;
    var id = cat;   // the first eight icons are in category order
    if (night && cat === CLEAR) { id = 8; }
    if (night && cat === PARTLY) { id = 9; }
    if (night && cat === SHOWERS) { id = 10; }
    var th = theme(), icon = ICONS[id];
    var sky = (night && cat !== STORM) ? th.moon : th.sun;
    var cloud = th.cloud, water = th.water;
    if (S.theme === THEME_PAPER) {
      sky = (night && cat !== STORM) ? 0x5500AA : 0xFF5500;
      cloud = 0x555555;
      water = 0x0055AA;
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

  function degrees(w) { return (w ? w.temp : '--') + '\u00b0'; }

  function pad(n) { return (n < 10 ? '0' : '') + n; }

  function formatClock(when) {
    var d = new Date(when * 1000), h = d.getHours();
    if (!S.h24) { h %= 12; if (h === 0) { h = 12; } }
    return h + ':' + pad(d.getMinutes());
  }

  function dateText() {
    var d = new Date(NOW * 1000);
    return ['SUN', 'MON', 'TUE', 'WED', 'THU', 'FRI', 'SAT'][d.getDay()] + ' ' + d.getDate() + ' ' +
      ['JAN', 'FEB', 'MAR', 'APR', 'MAY', 'JUN', 'JUL', 'AUG', 'SEP', 'OCT', 'NOV', 'DEC'][d.getMonth()];
  }

  function weekText() {   // ISO week
    var d = new Date(NOW * 1000);
    var day = Date.UTC(d.getFullYear(), d.getMonth(), d.getDate());
    var thursday = new Date(day + (3 - (d.getDay() + 6) % 7) * 86400000);
    var first = Date.UTC(thursday.getUTCFullYear(), 0, 1);
    return 'W' + pad(1 + Math.floor((thursday.getTime() - first) / (7 * 86400000)));
  }

  function drawDate(y, colour, weekColour) {
    var off = slide(W, 0);
    text(6 - off, y, dateText(), 2, colour);
    var sky = S.layout === LAYOUT_SUN || S.layout === LAYOUT_SKY;
    if (S.week) { textRight(W - 4 - off, y, weekText(), 2, sky ? theme().fg : weekColour); }
  }

  function rowContent() {
    if (S.row === ROW_SUN) {
      for (var i = 0; i < 4; i++) {
        if (WX.sun[i] > NOW) { return [(i & 1) ? 'SUNSET' : 'SUNRISE', formatClock(WX.sun[i])]; }
      }
      return ['SUNSET', '--'];
    }
    if (S.row === ROW_STEPS) { return ['STEPS', '6482']; }
    if (S.row === ROW_HEART) { return ['HEART', '64']; }
    if (S.row === ROW_BATTERY) { return ['BATTERY', '70%']; }
    return null;
  }

  // ---- Classic

  function drawWeather(top, height) {
    var now = currentWeather();
    var code = now ? now.code : 0;
    drawArt(4, top, div(W * 86, 200), height, code);

    var left = 4 + div(W * 86, 200) + 6, right = W - 3;
    var buf = degrees(now);
    var col = now ? tempColor(now.temp) : theme().dim;
    var k = S.hours === 3 ? 4 : 5;
    if (textWidth(buf, k) > right - left) { k = div(right - left + k, 6 * buf.length); }
    var room = right - left - textWidth('NOW', 2) - 2;
    if (now && S.hours === 3 && textWidth(buf, k) > room) { k = 3; }
    if (now && k === 3 && textWidth(buf, k) > room) { buf = buf.slice(0, -1); }
    if (textWidth(buf, k) <= room) { text(left, S.hours === 1 ? top + 2 : top + 2 + 7 * k - 14, 'NOW', 2, theme().dim); }
    textRight(right, top + 2, buf, k, col);

    var rowsTop = top + 7 * k + 3;
    var step = div(top + height - rowsTop, S.hours);
    if (S.hours === 1) {
      var by = rowsTop - 1 + div(top + height - rowsTop - 45, 2);
      var one = hourAt(1);
      var slid = slide(W - left, 2);
      text(left + slid, by, '1H', 2, theme().dim);
      if (one) { drawIcon(left + slid, by + 18, one.code, 3); }
      buf = one ? degrees(one) : '--';
      var freeW = right - left - (one ? ICON_W * 3 + 4 : 0);
      if (one && textWidth(buf, 3) > freeW) { buf = buf.slice(0, -1); }
      var tk = textWidth(buf, 3) > freeW ? 2 : 3;
      textRight(right + slid, by + 18 + div(27 - 7 * tk, 2), buf, tk, one ? tempColor(one.temp) : theme().dim);
      return;
    }
    for (var n = 0; n < S.hours; n++) {
      var y = rowsTop + n * step + div(step - 18, 2) + 1;
      var h = hourAt(n + 1);
      var move = slide(W - left, 2 + 2 * n);
      text(left + move, y + 2, (n + 1) + 'H', 2, theme().dim);
      if (h) {
        drawIcon(left + 26 + move, y, h.code, 2);
        textRight(right + move, y + 2, degrees(h), 2, tempColor(h.temp));
      } else {
        textRight(right + move, y + 2, '--', 2, theme().dim);
      }
    }
  }

  function drawClassic() {
    var row = S.row !== ROW_OFF, date = S.date;
    var ph = (row ? 7 : 8) + (date ? 0 : 1);
    var clockY = date ? 31 : 4;
    var clockH = 11 * ph - 1;
    var weatherY = clockY + clockH + 7;
    drawWeather(weatherY, (row ? H - 27 : H - 4) - weatherY);
    if (row) {
      var content = rowContent(), off = slide(W, 0);
      text(6 + off, H - 18, content[0], 2, accent());
      textRight(W - 4 + off, H - 18, content[1], 2, theme().fg);
    }
    if (date) { drawDate(6, theme().fg, accent()); }
    drawClock(clockY, 6, ph);
  }

  // ---- Sun path, Sky and the forecast columns

  var TWILIGHT = 2400, ARC_RX = 76;

  function sunSpan() {
    if (!WX.sun[0]) { return null; }
    if (NOW < WX.sun[0]) { return { from: WX.sun[1] - 86400, to: WX.sun[0], night: true }; }
    for (var i = 0; i < 3; i++) {
      if (NOW < WX.sun[i + 1]) { return { from: WX.sun[i], to: WX.sun[i + 1], night: i === 1 }; }
    }
    return null;
  }

  function skyColour(span) {
    if (S.theme !== 0) { fill(0, 0, W, SKY_H, S.theme === THEME_PAPER ? 0x55AAFF : theme().panel); return; }
    var c = [0x0000AA, 0x0055AA, 0x0055FF];
    if (span) {
      if (NOW - span.from < TWILIGHT || span.to - NOW < TWILIGHT) { c = [0x550055, 0xAA0055, 0xFF5500]; }
      else if (span.night) { c = [0x000000, 0x000055, 0x0000AA]; }
    }
    var bayer = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]];
    for (var y = 0; y < SKY_H; y++) {
      for (var x = 0; x < W; x++) {
        var v = div((y & ~1) * 32, SKY_H) + bayer[div(y, 2) & 3][div(x, 2) & 3];
        px[y * W + x] = c[div(v, 16)];
      }
    }
  }

  function inside(r, x, y) { return x >= r[0] && x < r[0] + r[2] && y >= r[1] && y < r[1] + r[3]; }

  function skyWeather(code, night, t, keep) {
    var th = theme(), cat = category(code & ~NIGHT);
    var snow = cat === SNOW || th.festive;
    var i, x, y;
    if (night && (cat === CLEAR || cat === PARTLY)) {
      for (i = 0; i < 14; i++) {
        if (t && (i + div(t, 3)) % 4 === 0) { continue; }
        x = 4 + hash(i, 3) % (W - 8);
        y = S.date ? 22 + hash(i, 5) % 36 : 4 + hash(i, 5) % 54;
        if (!inside(keep, x, y)) { roundDot(x, y, 4, 4, 0xFFFFFF); }
      }
    }
    if (cat === RAIN || cat === SHOWERS || cat === STORM || snow) {
      var n = cat === SHOWERS ? 12 : 22;
      for (i = 0; i < n; i++) {
        x = 3 + hash(i, 7) % (W - 8);
        y = (hash(i, 9) + t * (snow ? 2 : 6)) % (SKY_H - 6);
        if ((S.date && y < 24) || y > SKY_H - 20 || inside(keep, x, y)) { continue; }
        if (snow) { roundDot(x, y, 4, 4, 0xFFFFFF); }
        else { var rain = S.theme === THEME_PAPER ? 0x0000AA : th.water; fill(x + 2, y, 3, 3, rain); fill(x, y + 4, 3, 3, rain); }
      }
    }
    if (cat === FOG) {
      for (y = 30; y < 68; y += 9) {
        var shift = (div(y, 9) & 1) ? t % 8 : -(t % 8);
        for (x = -8; x < W + 8; x += 6) { if (!inside(keep, x + shift, y)) { roundDot(x + shift, y, 5, 5, th.dim); } }
      }
    }
  }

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
        if (night) {
          if (r2 <= 56 && (i - 4) * (i - 4) + (j + 3) * (j + 3) > 42) { fill(cx + i, cy + j, 1, 1, th.moon); }
        } else {
          var ray = r2 >= 64 + pulse * 17 && r2 <= 110 + pulse * 26 && (i === 0 || j === 0 || Math.abs(i) === Math.abs(j));
          if (r2 <= 36 || ray) { fill(cx + i, cy + j, 1, 1, th.sun); }
        }
      }
    }
  }

  function markColour(now) {
    if (S.accent >= 0) { return accent(); }
    return now ? tempColor(now.temp) : theme().dim;
  }

  function drawSunPath() {
    var span = sunSpan(), now = currentWeather(), t = sceneFrame() < 0 ? 0 : sceneFrame(), th = theme();
    var date = S.date;
    var base = 62, ry = date ? 36 : 52, k = date ? 4 : 5, iconK = date ? 2 : 3;
    var buf = degrees(now);
    var iconW = now ? ICON_W * iconK + 6 : 0;
    if (iconW + textWidth(buf, k) > 112) {
      k--;
      iconK = 2;
      iconW = now ? ICON_W * iconK + 6 : 0;
    }
    var x = div(W - iconW - textWidth(buf, k), 2);
    var y = base - 7 * k + 4;

    skyColour(span);
    if (now) { skyWeather(now.code, span && span.night, t, [x - 4, y - 4, iconW + textWidth(buf, k) + 8, 7 * k + 8]); }

    var share = span && span.to > span.from ? div((NOW - span.from) * 100, span.to - span.from) : 0;
    var p;
    for (var i = 0; i <= 100; i += 3) {
      p = arcPoint(i, base, ry);
      fill(p[0] - 1, p[1] - 1, 3, 3, (span && i <= share) ? (span.night ? th.moon : th.sun) : th.dim);
    }

    if (now) { drawIcon(x, y + div(7 * k - ICON_H * iconK, 2), now.code, iconK); }
    text(x + iconW, y, buf, k, th.fg);
    if (th.festive && x >= 48 && (!span || share > 30)) { drawTree(34, base, t); }

    if (span) {
      p = arcPoint(share, base, ry);
      drawBody(p[0], p[1], span.night, t);
    }
    text(4, SKY_H - 16, span ? formatClock(span.from) : '--', 2, th.fg);
    textRight(W - 4, SKY_H - 16, span ? formatClock(span.to) : '--', 2, th.fg);
    fill(0, SKY_H, W, 4, markColour(now));
  }

  function columnValue(x, width, dy, s, k, colour) {
    text(x + div(width - textWidth(s, k), 2), (k === 3 ? 204 : 207) + dy, s, k, colour);
  }

  function drawColumns() {
    var th = theme();
    var extra = S.row >= ROW_STEPS;
    var hours = S.hours;
    if (extra && hours > 2) { hours = 2; }
    var n = hours + (extra ? 1 : 0);
    var cw = div(W - 8 - 3 * (n - 1), n);
    var x, dy, buf;
    if (n === 1) {
      var one = hourAt(1);
      dy = slide(60, 0);
      fill(4, 171 + dy, cw, 4, one ? tempColor(one.temp) : th.rule);
      buf = one ? degrees(one) : '--';
      var lead = textWidth('1H', 2) + 10 + (one ? ICON_W * 3 + 12 : 0);
      var big = lead + textWidth(buf, 5) > cw ? 4 : 5;
      x = 4 + div(cw - lead - textWidth(buf, big), 2);
      text(x, 194 + dy, '1H', 2, th.dim);
      if (one) { drawIcon(x + textWidth('1H', 2) + 10, 188 + dy, one.code, 3); }
      text(x + lead, 202 - div(7 * big, 2) + dy, buf, big, th.fg);
      return;
    }
    var k = 3;
    for (var j = 0; j < hours; j++) {
      var w = hourAt(j + 1);
      if (textWidth(w ? degrees(w) : '--', 3) > cw) { k = 2; }
    }
    if (extra && textWidth(rowContent()[1], 3) > cw) { k = 2; }
    for (var i = 0; i < hours; i++) {
      x = 4 + i * (cw + 3);
      dy = slide(60, 2 * i);
      var h = hourAt(i + 1);
      fill(x, 171 + dy, cw, 4, h ? tempColor(h.temp) : th.rule);
      buf = (i + 1) + 'H';
      var hx = x + div(cw - (textWidth(buf, 2) + 6 + ICON_W * 2), 2);
      text(hx, 182 + dy, buf, 2, th.dim);
      if (h) { drawIcon(hx + textWidth(buf, 2) + 6, 180 + dy, h.code, 2); }
      columnValue(x, cw, dy, h ? degrees(h) : '--', k, th.fg);
    }
    if (!extra) { return; }
    x = 4 + hours * (cw + 3);
    dy = slide(60, 2 * hours);
    var content = rowContent();
    var label = content[0] === 'BATTERY' ? 'BATT' : content[0];
    fill(x, 171 + dy, cw, 4, accent());
    text(x + div(cw - textWidth(label, 2), 2), 182 + dy, label, 2, th.dim);
    columnValue(x, cw, dy, content[1], k, th.fg);
  }

  function drawSun() {
    drawSunPath();
    if (S.date) { drawDate(6, theme().fg, accent()); }
    drawColumns();
    drawClock(99, 6, 6);
  }

  function drawSky() {
    var now = currentWeather(), code = now ? now.code : 0;
    var date = S.date, anim = sceneFrame() < 0 ? 0 : sceneFrame(), th = theme();
    skyColour(sunSpan());

    var pitch = date ? 6 : 7;
    drawWeatherDots(W - ART_N * pitch - 1, date ? 21 : 6, pitch, code);

    if (date) { drawDate(6, th.fg, accent()); }

    var buf = degrees(now);
    var row = S.row !== ROW_OFF;
    var k = row ? 6 : 8;
    while (k > 3 && textWidth(buf, k) > (date ? 104 : 96)) { k--; }
    var head = date ? 22 : 2;
    text(6, row ? (date ? 24 : 12) : head + div(SKY_H - head - 7 * k, 2), buf, k, th.fg);

    if (S.row !== ROW_OFF) {
      for (var i = 0; i < 4; i++) {
        if (WX.sun[i] > NOW) {
          text(6, SKY_H - 18, ((i & 1) ? 'SET ' : 'RISE ') + formatClock(WX.sun[i]), 2, th.fg);
          break;
        }
      }
    }
    fill(0, SKY_H, W, 4, markColour(now));
    drawColumns();
    drawClock(99, 6, 6);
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
    var mark = markColour(at[0]);

    var off = slide(W, 0);
    drawDate(90, th.fg, mark);

    var row = S.row !== ROW_OFF;
    var base = row ? 189 : 208, least = row ? 18 : 24, range = row ? 26 : 38;
    var cw = div(W - 4, n);
    var bare = at.some(function (w) { return w && textWidth(degrees(w), 2) > cw - 8; });
    for (i = 0; i < n; i++) {
      var w = at[i];
      var mid = 2 + i * cw + div(cw, 2);
      var height = w ? least + div((w.temp - lo) * range, span) : least;
      height -= slide(height, 2 * i);
      var top = base - height;
      if (w) { drawIcon(mid - ICON_W, top - 40, w.code, 2); }
      var buf = w ? (bare ? '' + w.temp : degrees(w)) : '--';
      text(mid - div(textWidth(buf, 2), 2), top - 18, buf, 2, th.fg);
      var cells = n === 2 ? 8 : div(cw - 4, 6), bx = mid - cells * 3, rows = div(height + 3, 6);
      for (var y = base - 6, r = 0; y >= top - 1; y -= 6, r++) {
        var dot = !w ? th.rule : S.theme === THEME_MONO ? th.temp : rampColour(celsius(w.temp) - 2 * (rows - 1 - r));
        for (var col = 0; col < cells; col++) { roundDot(bx + col * 6, y, 5, 5, dot); }
      }
      buf = i ? i + 'H' : 'NOW';
      text(mid - div(textWidth(buf, 2), 2), base + 3, buf, 2, th.dim);
    }

    if (row) {
      fill(4, 208, W - 8, 1, th.rule);
      var content = rowContent();
      text(6 + off, 212, content[0], 2, mark);
      textRight(W - 4 + off, 212, content[1], 2, th.fg);
    }
    drawClock(5, 6, 7);
  }

  // ---- Stack

  function drawStack() {
    var th = theme(), now = currentWeather(), mark = markColour(now);
    var date = S.date, row = S.row !== ROW_OFF, left = S.side === 1;
    var wx = left ? 4 : W - 4 - SIDE_W;
    var cx = left ? W - 109 : 4;
    var off = slide(W, 0);
    if (date) { drawDate(6, th.fg, accent()); }

    var top = date ? 28 : 4, bottom = row ? 200 : 226;
    var ph = div(bottom - top - 6, 22);
    var y2 = bottom - (11 * ph - 1);

    var artH = 68 + div(bottom - top - 172, 2);
    drawArt(wx, top, SIDE_W, artH, now ? now.code : 0);
    var buf = degrees(now);
    var ty = top + artH + 6;
    textRight(wx + SIDE_W, ty, buf, 3, mark);
    var bare = false;
    for (var j = 1; j <= S.hours; j++) {
      var w = hourAt(j);
      if (w && textWidth(degrees(w), 2) > SIDE_W - 34) { bare = true; }
    }
    var rowsTop = ty + 26;
    var step = div(bottom - rowsTop, S.hours > 1 ? S.hours : 2);
    if (S.hours === 1) {
      var by = ty + 21 + div(bottom - ty - 21 - 68, 2);
      var one = hourAt(1);
      var slid = (left ? -1 : 1) * slide(SIDE_W + 8, 2);
      text(wx + div(SIDE_W - textWidth('1H', 2), 2) + slid, by, '1H', 2, th.dim);
      if (one) { drawIcon(wx + div(SIDE_W - ICON_W * 3, 2) + slid, by + 17, one.code, 3); }
      buf = one ? degrees(one) : '--';
      text(wx + div(SIDE_W - textWidth(buf, 3), 2) + slid, by + 47, buf, 3, one ? tempColor(one.temp) : th.dim);
    }
    for (var i = 1; i <= S.hours && S.hours > 1; i++) {
      var y = rowsTop + (i - 1) * step + div(step - 18, 2);
      var h = hourAt(i);
      var move = (left ? -1 : 1) * slide(SIDE_W + 8, 2 * i);
      fill(wx + move, y, 4, 18, h ? tempColor(h.temp) : th.rule);
      if (h) {
        drawIcon(wx + 8 + move, y, h.code, 2);
        buf = bare ? '' + h.temp : degrees(h);
      } else {
        buf = '--';
      }
      textRight(wx + SIDE_W + move, y + 2, buf, 2, th.fg);
    }

    if (row) {
      fill(4, 204, W - 7, 3, mark);
      var content = rowContent();
      text(6 + off, 212, content[0], 2, th.dim);
      textRight(W - 4 + off, 212, content[1], 2, th.fg);
    }

    function fourDigits(when) {
      var d = new Date(when * 1000), hr = d.getHours(), m = d.getMinutes();
      if (!S.h24) { hr %= 12; if (hr === 0) { hr = 12; } }
      return [div(hr, 10), hr % 10, div(m, 10), m % 10];
    }
    var digits = fourDigits(NOW), old = fourDigits(NOW - 60);
    var min = new Date(NOW * 1000).getMinutes();
    var changed = [min === 0, min === 0, min % 10 === 0, true];
    for (var n = 0; n < 4; n++) {
      drawDigit(digits[n], old[n], cx + (n % 2) * 57, n < 2 ? top : y2, 7, ph,
                buildAll || changed[n] ? frame : -1, n, n < 2 || !now ? th.fg : mark);
    }
    wipeBar(cx, 105, top, bottom - top, mark);
  }

  // One screen. `state` = { settings, weather, now, frame, buildAll, time, prev }.
  function render(state) {
    S = state.settings;
    WX = state.weather;
    NOW = state.now;
    frame = state.frame;
    buildAll = state.buildAll;
    saver = !!state.saver;
    sTime = state.time;
    sPrev = state.prev;
    fill(0, 0, W, H, theme().bg);
    if (S.layout === LAYOUT_SUN) { drawSun(); }
    else if (S.layout === LAYOUT_SKY) { drawSky(); }
    else if (S.layout === LAYOUT_RAMP) { drawRamp(); }
    else if (S.layout === LAYOUT_STACK) { drawStack(); }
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

    var context = canvas.getContext && canvas.getContext('2d');
    var timer = null;
    var h24 = !/AM|PM/i.test(new Date(2000, 0, 1, 15).toLocaleTimeString());

    function value(key, fallback) {
      var item = clayConfig.getItemByMessageKey(key);
      var v = item ? item.get() : undefined;
      return v === undefined || v === '' ? fallback : +v;
    }

    function settings() {
      return { animate: value('ANIMATE', 1), hours: value('HOURS', 3), row: value('ROW', 1),
               theme: value('THEME', 0), accent: value('ACCENT', -1), week: value('SHOW_WEEK', 1),
               date: value('SHOW_DATE', 1), layout: value('LAYOUT', 1), side: value('SIDE', 0),
               clockfx: value('CLOCK_FX', 0), h24: h24 };
    }

    function paint(step, minuteOnly) {
      var now = Math.floor(Date.now() / 1000);
      var s = settings();
      var time = timeText(now, h24);
      var screen = render({ settings: s, weather: sample(now, !!value('UNITS', 0)), now: now,
                            frame: step, buildAll: step >= 0 && !minuteOnly, saver: minuteOnly, time: time,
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
      var saving = value('ANIMATE', 1) === 2;
      var end = !saving ? FRAMES : value('CLOCK_FX', 0) === FX_BOARD ? BOARD_FRAMES : CLOCK_FRAMES;
      var step = 0;
      paint(0, saving);
      timer = setInterval(function () {
        step++;
        if (step >= end) { stop(); paint(-1); return; }
        paint(step, saving);
      }, FRAME_MS);
    }

    canvas.onclick = play;
    ['THEME', 'ACCENT', 'SHOW_DATE', 'SHOW_WEEK', 'SIDE', 'HOURS', 'ROW', 'UNITS'].forEach(function (key) {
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
