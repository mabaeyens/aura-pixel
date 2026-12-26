// Aura Pixel: a pixel-type weather watchface for Pebble Time 2.
// Everything on screen is drawn from the small bitmaps in font.h and a few
// procedural shapes, so the face ships no image resources besides its menu icon.

#include <pebble.h>
#include "message_keys.auto.h"
#include "font.h"

// ---- Settings ----------------------------------------------------------------

enum { ROW_OFF, ROW_SUN, ROW_STEPS, ROW_BATTERY, ROW_HEART };

typedef struct {
  uint8_t animate;   // 0 still, 1 animated
  uint8_t hours;     // forecast rows, 1..3
  uint8_t row;       // ROW_*
  uint8_t theme;     // index into THEMES
  int8_t accent;     // index into ACCENTS, -1 = the scheme's own
  uint8_t week;      // 1 shows the week number
} Settings;

// ---- Weather -----------------------------------------------------------------

#define HOURLY 8
#define NIGHT_BIT 0x80
#define TEMP_BIAS 100   // hourly temperatures travel as unsigned bytes

typedef struct {
  int32_t fetched;            // epoch of the fetch, 0 = never
  int32_t base;               // epoch of hourly[0]
  int32_t sun[4];             // today's rise, set, tomorrow's rise, set
  int16_t temp;
  uint8_t code;               // WMO code, NIGHT_BIT set after dark
  uint8_t fahrenheit;
  uint8_t hourly[HOURLY * 2]; // temp + TEMP_BIAS, code
} Weather;

#define PKEY_SETTINGS 1
#define PKEY_WEATHER  2

static Settings s_cfg = { .animate = 1, .hours = 3, .row = ROW_SUN, .theme = 0, .accent = -1, .week = 1 };
static Weather s_wx;

// ---- Colour schemes ----------------------------------------------------------

typedef struct {
  uint32_t bg, fg, dim, rule, accent, panel, sun, cloud, water, moon;
  uint32_t temp;      // 0 = Aura temperature ramp, else one fixed colour
  bool festive;       // snow and a tree in the weather panel
} Theme;

static const Theme THEMES[] = {
  // bg       fg        dim       rule      accent    panel     sun       cloud     water     moon      temp
  { 0x000000, 0xFFFFFF, 0xAAAAAA, 0x555555, 0xFF5555, 0x000055, 0xFFAA00, 0xFFFFFF, 0x55AAFF, 0xFFFFAA, 0, false },        // Aura
  { 0x005500, 0xFFFFFF, 0xAAFFAA, 0x00AA55, 0xFF0000, 0x550000, 0xFFFF55, 0xFFFFFF, 0xAAFFFF, 0xFFFFAA, 0xFFFF55, true }, // Christmas
  { 0x000055, 0xFFFFFF, 0xAAFFFF, 0x0055AA, 0x00FFFF, 0x0055AA, 0xFFFF55, 0xAAFFFF, 0x00FFFF, 0xFFFFFF, 0xAAFFFF, false },// Ocean
  { 0x550055, 0xFFFFAA, 0xFFAAAA, 0xAA0055, 0xFF5500, 0xAA0055, 0xFFFF00, 0xFFAAAA, 0xFFAA00, 0xFFFFAA, 0xFFAA00, false },// Sunset
  { 0x000000, 0x00FFFF, 0xFF55FF, 0x5500AA, 0xFF00AA, 0x000000, 0xFFFF00, 0x00FFFF, 0xFF00FF, 0xFFFFAA, 0xAAFF00, false },// Neon
  { 0x000000, 0xFFFFFF, 0xAAAAAA, 0x555555, 0xFFFFFF, 0x000000, 0xFFFFFF, 0xAAAAAA, 0xAAAAAA, 0xFFFFFF, 0xFFFFFF, false },// Mono
  { 0xFFFFFF, 0x000000, 0x555555, 0xAAAAAA, 0xFF5500, 0x55AAFF, 0xFFAA00, 0xFFFFFF, 0x0000AA, 0x5555AA, 0x000000, false },// Paper
};

static const uint32_t ACCENTS[] = {
  0xFF5555, 0xFF5500, 0xFFAA00, 0xAAFF00, 0x00AA55,
  0x00FFFF, 0x55AAFF, 0xAA55FF, 0xFF00AA, 0xFFAAFF,
};

static const Theme *theme(void) { return &THEMES[s_cfg.theme]; }
static uint32_t accent(void) { return s_cfg.accent < 0 ? theme()->accent : ACCENTS[s_cfg.accent]; }

// Aura's temperature ramp snapped to the 64-colour palette (see docs/PALETTE.md).
static uint32_t temp_color(int t) {
  if (theme()->temp) return theme()->temp;
  if (s_wx.fahrenheit) t = (t - 32) * 5 / 9;
  if (t < 0)  return 0xAA55FF;
  if (t < 8)  return 0x55AAFF;
  if (t < 14) return 0x00AAAA;
  if (t < 20) return 0x55AA00;
  if (t < 26) return 0xFFAA00;
  if (t < 32) return 0xFF5500;
  return 0xFF0000;
}

// ---- State -------------------------------------------------------------------

#define FRAME_MS    90
#define FRAMES      28   // one burst, about 2.5 s
#define BUILD_FRAMES 8   // digit pixels assembling
#define SCROLL_FRAMES 10

static Window *s_window;
static Layer *s_layer;
static AppTimer *s_timer;
static int s_frame = -1;          // -1 = at rest
static char s_time[6], s_prev[6]; // for animating only the digits that changed
static bool s_build_all;          // assemble every digit, not only changed ones

// ---- Drawing primitives ------------------------------------------------------

static void fill(GContext *ctx, int x, int y, int w, int h, uint32_t c) {
  graphics_context_set_fill_color(ctx, GColorFromHEX(c));
  graphics_fill_rect(ctx, GRect(x, y, w, h), 0, GCornerNone);
}

static int text_width(const char *s, int k) { return (int)strlen(s) * 6 * k - k; }

static void text(GContext *ctx, int x, int y, const char *s, int k, uint32_t c) {
  graphics_context_set_fill_color(ctx, GColorFromHEX(c));
  for (; *s; s++, x += 6 * k) {
    const uint8_t *g = glyph(*s);
    if (!g) continue;
    for (int row = 0; row < 7; row++) {
      for (int col = 0; col < 5; col++) {
        if (g[row] & (16 >> col)) {
          graphics_fill_rect(ctx, GRect(x + col * k, y + row * k, k, k), 0, GCornerNone);
        }
      }
    }
  }
}

static void text_right(GContext *ctx, int right, int y, const char *s, int k, uint32_t c) {
  text(ctx, right - text_width(s, k), y, s, k, c);
}

// A repeatable pseudo-random number per pixel, so particle paths don't jitter.
static int hash(int a, int b) {
  return (int)(((uint32_t)(a * 73 + 11) * 2654435761u ^ (uint32_t)(b * 151 + 7) * 40503u) >> 7 & 0x7FFF);
}

static void dotted_rule(GContext *ctx, int w, int y) {
  for (int x = 4; x < w - 4; x += 3) fill(ctx, x, y, 1, 1, theme()->rule);
}

// ---- Clock -------------------------------------------------------------------

// Dot-matrix digits: 7 x 11 cells of px by py, each dot one pixel short of its
// cell. While `build` is in 0..BUILD_FRAMES the dots fly in from a scatter.
static void draw_digit(GContext *ctx, int d, int x, int y, int px, int py, int build, int seed) {
  for (int row = 0; row < 11; row++) {
    for (int col = 0; col < 7; col++) {
      if (!(BIG_DIGITS[d][row] & (64 >> col))) continue;
      int dx = 0, dy = 0;
      if (build >= 0 && build < BUILD_FRAMES) {
        int h = hash(seed * 100 + row, col);
        int left = BUILD_FRAMES - build;
        if (h % 4 == 0 && build < 2) continue;
        dx = (h % 15 - 7) * left / 3;
        dy = ((h >> 4) % 15 - 7) * left / 3;
      }
      fill(ctx, x + col * px + dx, y + row * py + dy, px - 1, py - 1, theme()->fg);
    }
  }
}

static void draw_clock(GContext *ctx, int w, int y, int px, int py) {
  int dw = 7 * px - 1, cw = 2 * px - 1, sp = px - 2;
  int digits = (int)strlen(s_time) - 1;
  int total = digits * dw + cw + digits * sp;
  int x = (w - total) / 2;
  int offset = (int)strlen(s_prev) - (int)strlen(s_time);
  for (int i = 0; s_time[i]; i++) {
    if (s_time[i] == ':') {
      for (int row = 0; row < 2; row++) {
        int cy = y + (row ? 7 : 3) * py - py / 2;
        for (int a = 0; a < 2; a++) {
          for (int b = 0; b < 2; b++) fill(ctx, x + a * px, cy + b * py, px - 1, py - 1, accent());
        }
      }
      x += cw + sp;
      continue;
    }
    int j = i + offset;
    bool changed = s_build_all || j < 0 || s_prev[j] != s_time[i];
    draw_digit(ctx, s_time[i] - '0', x, y, px, py, changed ? s_frame : -1, i);
    x += dw + sp;
  }
}

// ---- Weather art -------------------------------------------------------------

enum { WX_CLEAR, WX_PARTLY, WX_CLOUD, WX_FOG, WX_RAIN, WX_SNOW, WX_STORM, WX_SHOWERS };

// WMO weather codes, as Open-Meteo reports them.
static int wx_category(int code) {
  if (code <= 0) return WX_CLEAR;
  if (code <= 2) return WX_PARTLY;
  if (code == 3) return WX_CLOUD;
  if (code == 45 || code == 48) return WX_FOG;
  if (code >= 71 && code <= 77) return WX_SNOW;
  if (code == 85 || code == 86) return WX_SNOW;
  if (code >= 95) return WX_STORM;
  if (code >= 80 && code <= 82) return WX_SHOWERS;   // passing rain: sun or moon stays out
  if (code >= 51) return WX_RAIN;
  return WX_CLOUD;
}

#define CELL 4   // art is a grid of 3 px dots on a 4 px pitch

static bool in_disc(int x, int y, int cx, int cy, int r) {
  return (x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r + r / 2;
}

static bool in_cloud(int x, int y, int cx, int cy) {
  return in_disc(x, y, cx - 5, cy, 3) || in_disc(x, y, cx, cy - 2, 5) || in_disc(x, y, cx + 5, cy, 3)
      || (x >= cx - 5 && x <= cx + 5 && y >= cy && y <= cy + 3);
}

// The colour of one art cell, or -1 for the panel showing through. `t` is the
// animation step; at rest it is 0.
static int32_t art_cell(int x, int y, int cols, int rows, int cat, bool night, int t) {
  const Theme *th = theme();
  int mx = cols / 2, my = rows / 2;
  int sway = (t / 4) % 4; if (sway == 3) sway = 1;   // 0 1 2 1

  if (th->festive) {
    // Snow falls behind a little tree in the lower right corner.
    int tx = cols - 5, up = rows - 2 - y;
    if (up >= 2 && up <= 8 && abs(x - tx) <= (9 - up) / 2) {
      return (hash(x, y) % 6 == 0) ? (((t / 3 + x) & 1) ? 0xFF0000 : 0xFFFF00) : 0x00AA00;
    }
    if (up >= 0 && up < 2 && x == tx) return 0xAA5500;
    if (up == 9 && x == tx) return 0xFFFF00;
    if (cat != WX_SNOW && hash(x, (y - t / 2 + 64 * rows) % rows) % 29 == 0) return 0xFFFFFF;
  }

  bool showers = cat == WX_SHOWERS;
  bool partly = cat == WX_PARTLY || showers;
  int ox = partly ? mx + 4 : mx, oy = partly ? my - 4 : my;
  int r = partly ? 4 : 5;
  if (th->festive) { ox -= 4; oy -= 2; if (!partly) mx -= 2; }   // keep sun and moon clear of the tree

  if (cat == WX_CLEAR || partly) {
    int cx = partly ? mx - 2 : -99, cy = showers ? my : my + 4;
    if (partly && in_cloud(x, y, cx + sway - 1, cy)) return th->cloud;
    if (partly) {
      for (int j = -1; j <= 1; j++) {
        for (int i = -1; i <= 1; i++) if (in_cloud(x + i, y + j, cx + sway - 1, cy)) return -1;
      }
    }
    int under = y - (cy + 5);
    if (showers && under >= 0 && under <= 5 && abs(x - cx) <= 7 && (x - cx + 9) % 3 == 0) {
      if ((under - t + x * 2 + 640) % 4 < 2) return th->water;
    }
    if (night) {
      if (in_disc(x, y, ox, oy, r) && !in_disc(x, y, ox + 3, oy - 2, r - 1)) return th->fg == 0 ? 0xFFFFAA : th->moon;
      // Three four-pointed stars, their tips twinkling, and a few faint dots.
      const int stars[3][2] = { { 3, 3 }, { cols - 4, rows - 7 }, { 4, rows - 3 } };
      for (int i = 0; i < 3; i++) {
        int sx = abs(x - stars[i][0]), sy = abs(y - stars[i][1]);
        if (sx + sy == 0) return 0xFFFFFF;
        if (sx + sy == 1 && (t == 0 || (t / 4 + i) % 3 != 1)) return 0xFFFFFF;
      }
      if (hash(x, y) % 43 == 0 && (t == 0 || (hash(y, x) + t / 3) % 3)) return 0xFFFFFF;
      return -1;
    }
    if (in_disc(x, y, ox, oy, r)) return th->sun;
    // Eight rays that breathe in and out while animating.
    int dx = x - ox, dy = y - oy;
    bool on_axis = dx == 0 || dy == 0 || abs(dx) == abs(dy);
    int d = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
    int lo = r + 2 + (t / 3) % 2, hi = lo + 2;
    if (abs(dx) == abs(dy)) { lo = lo * 3 / 4; hi = hi * 3 / 4; }
    return (on_axis && d >= lo && d <= hi) ? (int32_t)th->sun : -1;
  }

  if (cat == WX_FOG) {
    if (y >= my - 6 && y <= my + 6 && (y - my + 6) % 3 == 0) {
      int shift = ((y / 3) & 1) ? sway : -sway;
      return (abs(x - mx - shift * 2) <= 8) ? (int32_t)th->cloud : -1;
    }
    return -1;
  }

  int cy = cat == WX_CLOUD ? my : my - 3;
  if (in_cloud(x, y, mx + sway - 1, cy)) return th->cloud;
  if (cat == WX_CLOUD) return in_cloud(x, y, mx + 4 - sway, cy - 5) ? (int32_t)th->rule : -1;

  int below = y - (cy + 5);
  if (below < 0 || below > 6 || abs(x - mx) > 7) return -1;
  if (cat == WX_STORM) {
    bool bolt = (below < 3 && x == mx + 1 - below) || (below == 3 && x >= mx - 1 && x <= mx + 1)
             || (below > 3 && x == mx + 4 - below);
    return (bolt && (t / 2) % 4 != 1) ? (int32_t)th->sun : -1;
  }
  if ((x - mx + 8) % 3 != 0) return -1;
  int fall = (below - (cat == WX_RAIN ? t : t / 2) + x * 2 + 640) % 4;
  if (cat == WX_RAIN) return fall < 2 ? (int32_t)th->water : -1;
  return fall == 0 ? (int32_t)0xFFFFFF : -1;
}

static void draw_art(GContext *ctx, GRect box, int code) {
  graphics_context_set_fill_color(ctx, GColorFromHEX(theme()->panel));
  graphics_fill_rect(ctx, box, 6, GCornersAll);
  int cols = (box.size.w - 4) / CELL, rows = (box.size.h - 4) / CELL;
  int x0 = box.origin.x + (box.size.w - cols * CELL) / 2;
  int y0 = box.origin.y + (box.size.h - rows * CELL) / 2;
  int cat = s_wx.fetched ? wx_category(code & ~NIGHT_BIT) : WX_CLOUD;
  int t = s_frame < 0 ? 0 : s_frame;
  for (int y = 0; y < rows; y++) {
    for (int x = 0; x < cols; x++) {
      int32_t c = art_cell(x, y, cols, rows, cat, code & NIGHT_BIT, t);
      if (c >= 0) fill(ctx, x0 + x * CELL, y0 + y * CELL, CELL - 1, CELL - 1, c);
    }
  }
}

static void draw_icon(GContext *ctx, int x, int y, int code) {
  // Indexed by weather category, in the order of the WX_ enum.
  static const uint8_t DAY[] = { ICON_CLEAR, ICON_PARTLY, ICON_CLOUD, ICON_FOG,
                                 ICON_RAIN, ICON_SNOW, ICON_STORM, ICON_SHOWERS };
  int cat = wx_category(code & ~NIGHT_BIT);
  bool night = code & NIGHT_BIT;
  int id = DAY[cat];
  if (night && cat == WX_CLEAR) id = ICON_MOON;
  if (night && cat == WX_PARTLY) id = ICON_MOON_PARTLY;
  if (night && cat == WX_SHOWERS) id = ICON_MOON_SHOWERS;
  const Theme *th = theme();
  const Icon *icon = &ICONS[id];
  uint32_t sky = (night && cat != WX_STORM) ? th->moon : th->sun;
  uint32_t cloud = th->cloud == th->bg ? th->fg : th->cloud;   // white clouds on the Paper scheme
  for (int r = 0; r < ICON_H; r++) {
    for (int i = 0; i < ICON_W; i++) {
      uint16_t bit = 1 << (ICON_W - 1 - i);
      if (icon->cloud[r] & bit) fill(ctx, x + i * 2, y + r * 2, 2, 2, cloud);
      else if (icon->sky[r] & bit) fill(ctx, x + i * 2, y + r * 2, 2, 2, sky);
      else if (icon->water[r] & bit) fill(ctx, x + i * 2, y + r * 2, 2, 2, th->water);
    }
  }
}

// ---- Forecast ----------------------------------------------------------------

// The hourly entry `ahead` hours after the current one; false once the data has
// run out, so a stale forecast shows dashes instead of the wrong hour.
static bool hour_at(int ahead, int *temp, int *code) {
  if (!s_wx.fetched) return false;
  int32_t since = (int32_t)time(NULL) - s_wx.base;
  int i = (since < 0 ? 0 : since / 3600) + ahead;
  if (i >= HOURLY) return false;
  *temp = s_wx.hourly[i * 2] - TEMP_BIAS;
  *code = s_wx.hourly[i * 2 + 1];
  return true;
}

static void draw_weather(GContext *ctx, int w, int top, int height) {
  int now_temp = s_wx.temp, now_code = s_wx.code;
  bool have = s_wx.fetched && time(NULL) - s_wx.fetched < 3600;
  if (!have) have = hour_at(0, &now_temp, &now_code);

  draw_art(ctx, GRect(4, top, w * 86 / 200, height), now_code);

  int left = 4 + w * 86 / 200 + 6, right = w - 3;
  char buf[8];
  if (have) snprintf(buf, sizeof(buf), "%d\xB0", now_temp);
  else snprintf(buf, sizeof(buf), "--\xB0");
  uint32_t col = have ? temp_color(now_temp) : theme()->dim;
  // Fewer forecast rows leave room for a larger current temperature.
  int k = (s_cfg.hours == 1) ? 5 : (s_cfg.hours == 2) ? 4 : 3;
  if (text_width(buf, k) > right - left) k = (right - left + k) / (6 * (int)strlen(buf));
  // "NOW" is as large as the hour labels. At the small size a long temperature
  // such as -12 gives up its degree sign to make room; larger temperatures
  // (fewer forecast rows) simply go without the label.
  int room = right - left - text_width("NOW", 2) - 2;
  if (have && k == 3 && text_width(buf, k) > room) buf[strlen(buf) - 1] = '\0';
  if (text_width(buf, k) <= room) text(ctx, left, top + 2 + 7 * k - 14, "NOW", 2, theme()->dim);
  text_right(ctx, right, top + 2, buf, k, col);

  int rows_top = top + 7 * k + 5;
  int rows_h = top + height - rows_top;
  int step = rows_h / s_cfg.hours;
  for (int n = 0; n < s_cfg.hours; n++) {
    int y = rows_top + n * step + (step - 18) / 2;
    int temp = 0, code = 0;
    bool ok = hour_at(n + 1, &temp, &code);
    snprintf(buf, sizeof(buf), "%dH", n + 1);
    text(ctx, left, y + 2, buf, 2, theme()->dim);
    if (ok) {
      draw_icon(ctx, left + 26, y, code);
      snprintf(buf, sizeof(buf), "%d\xB0", temp);
      text_right(ctx, right, y + 2, buf, 2, temp_color(temp));
    } else {
      text_right(ctx, right, y + 2, "--", 2, theme()->dim);
    }
  }
}

// ---- Date row and bottom row -------------------------------------------------

// How far a scrolling row still is from its resting place.
static int scroll_offset(int w) {
  if (s_frame < 0 || s_frame >= SCROLL_FRAMES) return 0;
  int left = SCROLL_FRAMES - s_frame;
  return w * left * left / (SCROLL_FRAMES * SCROLL_FRAMES);
}

static void upcase(char *s) {
  for (; *s; s++) if (*s >= 'a' && *s <= 'z') *s -= 32;
}

static void draw_date(GContext *ctx, int w, struct tm *t) {
  char day[4], mon[4], date[16], week[6], num[3];
  strftime(day, sizeof(day), "%a", t);
  strftime(mon, sizeof(mon), "%b", t);
  upcase(day);
  upcase(mon);
  snprintf(date, sizeof(date), "%s %d %s", day, t->tm_mday, mon);
  strftime(num, sizeof(num), "%V", t);   // ISO week
  snprintf(week, sizeof(week), "W%s", num);

  int off = scroll_offset(w);
  text(ctx, 6 - off, 6, date, 2, theme()->fg);
  if (s_cfg.week) text_right(ctx, w - 4 + off, 6, week, 2, accent());
}

static void format_clock(time_t when, char *out, size_t size) {
  struct tm *t = localtime(&when);
  int h = t->tm_hour;
  if (!clock_is_24h_style()) { h %= 12; if (h == 0) h = 12; }
  snprintf(out, size, "%d:%02d", h, t->tm_min);
}

static void draw_row(GContext *ctx, int w, int y) {
  char label[10] = "", value[12] = "--";
  switch (s_cfg.row) {
    case ROW_SUN: {
      time_t now = time(NULL);
      snprintf(label, sizeof(label), "SUNSET");
      for (int i = 0; s_wx.fetched && i < 4; i++) {
        if (s_wx.sun[i] > now) {
          snprintf(label, sizeof(label), (i & 1) ? "SUNSET" : "SUNRISE");
          format_clock(s_wx.sun[i], value, sizeof(value));
          break;
        }
      }
      break;
    }
    case ROW_STEPS:
      snprintf(label, sizeof(label), "STEPS");
#if defined(PBL_HEALTH)
      snprintf(value, sizeof(value), "%d", (int)health_service_sum_today(HealthMetricStepCount));
#endif
      break;
    case ROW_HEART: {
      snprintf(label, sizeof(label), "HEART");
#if defined(PBL_HEALTH)
      int hr = (int)health_service_peek_current_value(HealthMetricHeartRateBPM);
      if (hr > 0) snprintf(value, sizeof(value), "%d", hr);
#endif
      break;
    }
    case ROW_BATTERY:
      snprintf(label, sizeof(label), "BATTERY");
      snprintf(value, sizeof(value), "%d%%", battery_state_service_peek().charge_percent);
      break;
    default:
      return;
  }
  int off = scroll_offset(w);
  text(ctx, 6 + off, y, label, 2, accent());
  text_right(ctx, w - 4 + off, y, value, 2, theme()->fg);
}

// ---- Face --------------------------------------------------------------------

static void face_update_proc(Layer *layer, GContext *ctx) {
  GRect b = layer_get_bounds(layer);
  int w = b.size.w, h = b.size.h;
  time_t now = time(NULL);
  struct tm t = *localtime(&now);

  fill(ctx, 0, 0, w, h, theme()->bg);

  // Without a bottom row the clock and the weather block both grow.
  bool row = s_cfg.row != ROW_OFF;
  int py = row ? 7 : 8;
  int clock_y = 31;
  int clock_h = 11 * py - 1;
  int weather_y = clock_y + clock_h + 7;
  int weather_h = (row ? h - 27 : h - 4) - weather_y;

  draw_weather(ctx, w, weather_y, weather_h);
  dotted_rule(ctx, w, 27);
  dotted_rule(ctx, w, clock_y + clock_h + 3);
  if (row) {
    dotted_rule(ctx, w, h - 23);
    draw_row(ctx, w, h - 18);
  }
  draw_date(ctx, w, &t);
  draw_clock(ctx, w, clock_y, 6, py);   // last, so flying pixels pass over the rest
}

// ---- Animation ---------------------------------------------------------------

static void frame_tick(void *data) {
  s_timer = NULL;
  if (++s_frame >= FRAMES) {
    s_frame = -1;
    s_build_all = false;
  } else {
    s_timer = app_timer_register(FRAME_MS, frame_tick, NULL);
  }
  layer_mark_dirty(s_layer);
}

static void animate(bool build_all) {
  if (!s_cfg.animate) { layer_mark_dirty(s_layer); return; }
  if (s_timer) app_timer_cancel(s_timer);
  s_build_all = build_all;
  s_frame = 0;
  s_timer = app_timer_register(FRAME_MS, frame_tick, NULL);
  layer_mark_dirty(s_layer);
}

static void set_time(void) {
  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  int h = t->tm_hour;
  if (!clock_is_24h_style()) { h %= 12; if (h == 0) h = 12; }
  strcpy(s_prev, s_time);
  snprintf(s_time, sizeof(s_time), clock_is_24h_style() ? "%02d:%02d" : "%d:%02d", h, t->tm_min);
}

// ---- Events ------------------------------------------------------------------

// The phone fetches on its own timer, but its JS can be suspended, so the watch
// also asks once the data is half an hour old.
static void request_weather_if_stale(void) {
  static time_t asked;
  time_t now = time(NULL);
  if (now - s_wx.fetched < 30 * 60 || now - asked < 10 * 60) return;
  DictionaryIterator *out;
  if (app_message_outbox_begin(&out) != APP_MSG_OK) return;
  dict_write_uint8(out, MESSAGE_KEY_REQUEST, 1);
  if (app_message_outbox_send() == APP_MSG_OK) asked = now;
}

static void tick_handler(struct tm *t, TimeUnits units) {
  set_time();
  animate(false);
  if (t->tm_min % 5 == 0) request_weather_if_stale();
}

// Shake detection from the raw accelerometer. A shake is several sharp changes
// of acceleration in quick succession; walking and raising the wrist stay below
// SHAKE_JOLT or don't repeat fast enough.
#define LIGHT_MS        3000
#define SHAKE_JOLT      1500   // mG of change between samples, summed over x, y, z
#define SHAKE_JOLTS     3      // this many...
#define SHAKE_WINDOW_MS 800    // ...within this time make a shake
#define SHAKE_REST_MS   1500   // then ignore motion this long

static AppTimer *s_light_timer;

static void light_off(void *data) {
  s_light_timer = NULL;
  light_enable(false);   // hands the backlight back to the system
}

static void light_for_a_moment(void) {
  light_enable(true);
  if (s_light_timer) app_timer_reschedule(s_light_timer, LIGHT_MS);
  else s_light_timer = app_timer_register(LIGHT_MS, light_off, NULL);
}

static void accel_handler(AccelData *data, uint32_t count) {
  static AccelData last;
  static uint64_t first, quiet_until;
  static int jolts;
  for (uint32_t i = 0; i < count; i++) {
    AccelData d = data[i];
    int change = abs(d.x - last.x) + abs(d.y - last.y) + abs(d.z - last.z);
    bool usable = last.timestamp && !d.did_vibrate && !last.did_vibrate;
    last = d;
    if (!usable || d.timestamp < quiet_until || change < SHAKE_JOLT) continue;
    if (!jolts || d.timestamp - first > SHAKE_WINDOW_MS) {
      jolts = 0;
      first = d.timestamp;
    }
    if (++jolts < SHAKE_JOLTS) continue;
    jolts = 0;
    quiet_until = d.timestamp + SHAKE_REST_MS;
    light_for_a_moment();
    animate(true);
  }
}

static void battery_handler(BatteryChargeState state) {
  if (s_cfg.row == ROW_BATTERY) layer_mark_dirty(s_layer);
}

// Clay selects arrive as numeric strings, toggles as integers.
static int tuple_int(Tuple *tp) {
  return (tp->type == TUPLE_CSTRING) ? atoi(tp->value->cstring) : (int)tp->value->int32;
}

static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static void sanitise(void) {
  s_cfg.animate = s_cfg.animate ? 1 : 0;
  s_cfg.hours = clamp(s_cfg.hours, 1, 3);
  s_cfg.row = clamp(s_cfg.row, ROW_OFF, ROW_HEART);
  s_cfg.theme = clamp(s_cfg.theme, 0, (int)ARRAY_LENGTH(THEMES) - 1);
  s_cfg.accent = clamp(s_cfg.accent, -1, (int)ARRAY_LENGTH(ACCENTS) - 1);
  s_cfg.week = s_cfg.week ? 1 : 0;
}

static void inbox_received_handler(DictionaryIterator *iter, void *context) {
  Tuple *tp;
  bool settings = false;
  if ((tp = dict_find(iter, MESSAGE_KEY_ANIMATE))) { s_cfg.animate = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_HOURS)))   { s_cfg.hours   = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_ROW)))     { s_cfg.row     = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_THEME)))   { s_cfg.theme   = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_ACCENT)))  { s_cfg.accent  = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_SHOW_WEEK))) { s_cfg.week = tuple_int(tp); settings = true; }
  if (settings) {
    sanitise();
    persist_write_data(PKEY_SETTINGS, &s_cfg, sizeof(s_cfg));
  }

  Tuple *hourly = dict_find(iter, MESSAGE_KEY_WX_HOURLY);
  Tuple *sun = dict_find(iter, MESSAGE_KEY_WX_SUN);
  if (hourly && hourly->length == sizeof(s_wx.hourly) && sun && sun->length == sizeof(s_wx.sun)) {
    memcpy(s_wx.hourly, hourly->value->data, sizeof(s_wx.hourly));
    memcpy(s_wx.sun, sun->value->data, sizeof(s_wx.sun));
    if ((tp = dict_find(iter, MESSAGE_KEY_WX_TEMP))) s_wx.temp = tp->value->int32;
    if ((tp = dict_find(iter, MESSAGE_KEY_WX_CODE))) s_wx.code = tp->value->int32;
    if ((tp = dict_find(iter, MESSAGE_KEY_WX_BASE))) s_wx.base = tp->value->int32;
    if ((tp = dict_find(iter, MESSAGE_KEY_WX_UNIT))) s_wx.fahrenheit = tp->value->int32;
    s_wx.fetched = time(NULL);
    persist_write_data(PKEY_WEATHER, &s_wx, sizeof(s_wx));
  }

  if (s_timer) layer_mark_dirty(s_layer);
  else if (settings) animate(true);
  else layer_mark_dirty(s_layer);
}

// ---- App ---------------------------------------------------------------------

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  s_layer = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_layer, face_update_proc);
  layer_add_child(root, s_layer);
}

static void window_unload(Window *window) { layer_destroy(s_layer); }

static void init(void) {
  if (persist_exists(PKEY_SETTINGS)) persist_read_data(PKEY_SETTINGS, &s_cfg, sizeof(s_cfg));
  if (persist_get_size(PKEY_WEATHER) == (int)sizeof(s_wx)) persist_read_data(PKEY_WEATHER, &s_wx, sizeof(s_wx));
  sanitise();
  set_time();

  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers){ .load = window_load, .unload = window_unload });
  window_stack_push(s_window, true);

  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
  battery_state_service_subscribe(battery_handler);
  accel_data_service_subscribe(5, accel_handler);   // five samples: a wake-up every 200 ms
  accel_service_set_sampling_rate(ACCEL_SAMPLING_25HZ);
  app_message_register_inbox_received(inbox_received_handler);
  app_message_open(1024, 64);
  animate(true);
}

static void deinit(void) {
  if (s_timer) app_timer_cancel(s_timer);
  tick_timer_service_unsubscribe();
  battery_state_service_unsubscribe();
  accel_data_service_unsubscribe();
  if (s_light_timer) { app_timer_cancel(s_light_timer); light_enable(false); }
  window_destroy(s_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
