// Aura Pixel: a pixel-type weather watchface for Pebble Time 2.
// Everything on screen is drawn from the small bitmaps in font.h and a few
// procedural shapes, so the face ships no image resources besides its menu icon.

#include <pebble.h>
#include "message_keys.auto.h"
#include "font.h"

// ---- Settings ----------------------------------------------------------------

// 2 and 4 were the Sky and Stack layouts; saved settings may still hold them.
enum { LAYOUT_CLASSIC = 0, LAYOUT_SUN = 1, LAYOUT_RAMP = 3, LAYOUT_BOARD = 5, LAYOUT_STATION = 6 };
enum { ROW_OFF, ROW_SUN, ROW_STEPS, ROW_BATTERY, ROW_HEART, ROW_DISTANCE, ROW_RAIN, ROW_UV, ROW_AQI, ROW_WIND, ROW_GUSTS, ROW_THREE };
enum { MODE_AUTO, MODE_LIGHT, MODE_DARK, MODE_TIMES };
enum { FX_ASSEMBLE, FX_DROP, FX_ROLL, FX_WIPE, FX_MIX, FX_BOARD };

typedef struct {
  uint8_t animate;   // 0 still, 1 animated, 2 battery saver
  uint8_t hours;     // forecast rows, 1..3
  uint8_t row;       // ROW_*
  uint8_t theme;     // index into THEMES
  int8_t accent;     // index into ACCENTS, -1 = the scheme's own
  uint8_t unused2;   // was the week number
  uint8_t date;      // 1 shows the date row
  uint8_t layout;    // LAYOUT_*
  uint8_t unused;    // was the size of the date and bottom rows
  uint8_t clockfx;   // FX_*
  uint8_t beads;     // 1 makes the 5 px dots 6 px wide, so they touch sideways
  uint8_t lines;     // 1 draws the separators
  uint8_t mode;      // MODE_*
  uint8_t station_sky;  // the Weather station icon sits on the sky colour
  uint8_t row_style;    // steps, battery, heart: 0 icon and value, 1 with a line of dots
  uint16_t step_goal;   // the steps that fill the line of dots
  uint8_t shake;        // 1 a shake lights the screen and plays the animation
  uint16_t light_from;  // MODE_TIMES, minutes after midnight
  uint16_t dark_from;
  uint8_t wind_unit;    // 0 km/h, 1 mph, 2 m/s
  uint8_t slot[3];      // the three readings of ROW_THREE, as ROW_ values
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
#define PKEY_CITY     3
#define PKEY_EXTRA    4

static Settings s_cfg = { .slot = { ROW_RAIN, ROW_WIND, ROW_UV }, .animate = 1, .hours = 3, .row = ROW_SUN, .theme = 0, .accent = -1, .date = 1, .step_goal = 10000, .layout = LAYOUT_BOARD, .clockfx = FX_BOARD, .lines = 1, .shake = 1, .light_from = 6 * 60, .dark_from = 23 * 60 };
static Weather s_wx;

// Kept apart from Weather so that an update leaves the stored forecast readable.
typedef struct {
  int32_t base;               // epoch of rain[0] and uv[0]
  int32_t aqi_at;             // when the air quality arrived, 0 = never
  int16_t aqi;                // European air quality index
  uint8_t rain[HOURLY];       // chance of precipitation, percent
  uint8_t uv[HOURLY];         // UV index
  uint8_t wind[HOURLY];       // in the chosen unit; 255 in any of these = not sent
  uint8_t gusts[HOURLY];
  uint8_t wind_unit;          // the unit wind and gusts arrived in
  uint8_t wind_dir[HOURLY];   // where it blows to, 1 (north) to 8 clockwise; 0 = not sent
} Extra;

static Extra s_extra;
static char s_city[24];   // the picked city, empty when the phone's position is used

// ---- Colour schemes ----------------------------------------------------------

typedef struct {
  uint32_t bg, fg, dim, rule, accent, panel, sun, cloud, water, moon;
  uint32_t temp;      // 0 = Aura temperature ramp, else one fixed colour
  bool festive;       // snow and a tree in the weather panel
} Theme;

// 6 was the Paper scheme, now Aura in light mode.
enum { THEME_MONO = 5, THEME_PAPER = 6 };

static const Theme THEMES[] = {
  // bg       fg        dim       rule      accent    panel     sun       cloud     water     moon      temp
  { 0x000000, 0xFFFFFF, 0xAAAAAA, 0x555555, 0xFF5555, 0x000055, 0xFFFF00, 0xFFFFFF, 0x55AAFF, 0xFFFFAA, 0, false },        // Aura
  { 0x005500, 0xFFFFFF, 0xAAFFAA, 0x00AA55, 0xFF0000, 0x550000, 0xFFFF55, 0xFFFFFF, 0xAAFFFF, 0xFFFFAA, 0xFFFF55, true }, // Christmas
  { 0x000055, 0xFFFFFF, 0xAAFFFF, 0x0055AA, 0x00FFFF, 0x0055AA, 0xFFFF55, 0xAAFFFF, 0x00FFFF, 0xFFFFFF, 0xAAFFFF, false },// Ocean
  { 0x550055, 0xFFFFAA, 0xFFAAAA, 0xAA0055, 0xFF5500, 0xAA0055, 0xFFFF00, 0xFFAAAA, 0xFFAA00, 0xFFFFAA, 0xFFAA00, false },// Sunset
  { 0x000000, 0x00FFFF, 0xFF55FF, 0x5500AA, 0xFF00AA, 0x000000, 0xFFFF00, 0x00FFFF, 0xFF00FF, 0xFFFFAA, 0xAAFF00, false },// Neon
  { 0x000000, 0xFFFFFF, 0xAAAAAA, 0x555555, 0xFFFFFF, 0x000000, 0xFFFFFF, 0xAAAAAA, 0xAAAAAA, 0xFFFFFF, 0xFFFFFF, false },// Mono
};

static const Theme LIGHT_THEMES[] = {
  { 0xFFFFFF, 0x000000, 0x555555, 0x000000, 0xFF5500, 0x0000AA, 0xFFFF00, 0xFFFFFF, 0x55AAFF, 0xFFFFAA, 0, false },// Aura
  { 0xFFFFFF, 0x005500, 0xAA0000, 0x005500, 0xFF0000, 0x550000, 0xFFFF55, 0xFFFFFF, 0xAAFFFF, 0xFFFFAA, 0xAA0000, true },// Christmas
  { 0xFFFFFF, 0x000055, 0x0055AA, 0x000055, 0x0055FF, 0x0055AA, 0xFFFF55, 0xAAFFFF, 0x00FFFF, 0xFFFFFF, 0x0000AA, false },// Ocean
  { 0xFFFFAA, 0x550055, 0xAA0055, 0x550055, 0xFF5500, 0xAA0055, 0xFFFF00, 0xFFAAAA, 0xFFAA00, 0xFFFFAA, 0xAA0000, false },// Sunset
  { 0xFFFFFF, 0x5500AA, 0xAA00AA, 0x5500AA, 0xFF00AA, 0x550055, 0xFFFF00, 0x00FFFF, 0xFF00FF, 0xFFFFAA, 0x0000FF, false },// Neon
  { 0xFFFFFF, 0x000000, 0x555555, 0x000000, 0x000000, 0x555555, 0xFFFFFF, 0xAAAAAA, 0xAAAAAA, 0xFFFFFF, 0x000001, false },// Mono
};

static const uint32_t ACCENTS[] = {
  0xFF5555, 0xFF5500, 0xFFAA00, 0xAAFF00, 0x00AA55,
  0x00FFFF, 0x55AAFF, 0xAA55FF, 0xFF00AA, 0xFFAAFF,
};

static bool s_light;   // the mode of the frame being drawn
static const Theme *theme(void) { return &(s_light ? LIGHT_THEMES : THEMES)[s_cfg.theme]; }

// Aura's temperature ramp in about 3 degree steps (see docs/PALETTE.md), with a
// darker set for the white Paper scheme.
static uint32_t ramp_color(int t) {   // Celsius
  static const int8_t UPTO[] = { -6, -1, 2, 5, 8, 11, 14, 17, 20, 23, 26, 32, 36, 40 };
  static const uint32_t C[] = { 0xAA00FF, 0xAA55FF, 0x5555FF, 0x0055FF, 0x00AAFF, 0x00FFFF, 0x00FFAA,
                                0x55FF55, 0xAAFF00, 0xFFFF00, 0xFFFF00, 0xFFAA00, 0xFF5500, 0xFF0000, 0xFF0055 };
  static const uint32_t PAPER[] = { 0xAA00FF, 0x5500AA, 0x0000AA, 0x0000FF, 0x0055AA, 0x005555, 0x005555,
                                    0x005500, 0x555500, 0xAA5500, 0xAA5500, 0xFF0000, 0xAA0000, 0x550000, 0x550000 };
  int i = 0;
  while (i < 14 && t >= UPTO[i]) i++;
  return s_light ? PAPER[i] : C[i];
}

static int celsius(int t) { return s_wx.fahrenheit ? (t - 32) * 5 / 9 : t; }

static uint32_t temp_color(int t) {
  if (theme()->temp) return theme()->temp;
  uint32_t c = ramp_color(celsius(t));
  if (s_light || s_cfg.theme != 0) return c;
  // the darkest steps are hard to read on black, so numbers use lighter ones
  switch (c) {
    case 0xAA00FF: return 0xAA55FF;
    case 0xAA55FF: return 0xAAAAFF;
    case 0x5555FF: case 0x0055FF: return 0x55AAFF;
    default: return c;
  }
}

static bool current_weather(int *temp, int *code);

// A picked accent wins. Otherwise Aura takes the current temperature's colour.
static uint32_t accent(void) {
  if (s_cfg.accent >= 0) return ACCENTS[s_cfg.accent];
  int temp, code;
  if (s_cfg.theme != 0) return theme()->accent;
  return current_weather(&temp, &code) ? temp_color(temp) : theme()->dim;
}

// ---- State -------------------------------------------------------------------

#define FRAME_MS    90
#define FRAMES      28   // one burst, about 2.5 s
#define BUILD_FRAMES 8   // digit pixels assembling
#define SCROLL_FRAMES 10
#define CLOCK_FRAMES 10  // Drop, Roll and Wipe
#define SCREEN_W     200
#define BOARD_FRAMES 21  // Airport board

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

static void text_xy(GContext *ctx, int x, int y, const char *s, int kx, int ky, uint32_t c) {
  graphics_context_set_fill_color(ctx, GColorFromHEX(c));
  for (; *s; s++, x += 6 * kx) {
    const uint8_t *g = glyph(*s);
    if (!g) continue;
    for (int row = 0; row < 7; row++) {
      for (int col = 0; col < 5; col++) {
        if (g[row] & (16 >> col)) {
          graphics_fill_rect(ctx, GRect(x + col * kx, y + row * ky, kx, ky), 0, GCornerNone);
        }
      }
    }
  }
}

static void text(GContext *ctx, int x, int y, const char *s, int k, uint32_t c) {
  text_xy(ctx, x, y, s, k, k, c);
}

static void text_right(GContext *ctx, int right, int y, const char *s, int k, uint32_t c) {
  text(ctx, right - text_width(s, k), y, s, k, c);
}

// A repeatable pseudo-random number per pixel, so particle paths don't jitter.
static int hash(int a, int b) {
  return (int)(((uint32_t)(a * 73 + 11) * 2654435761u ^ (uint32_t)(b * 151 + 7) * 40503u) >> 7 & 0x7FFF);
}

// ---- Motion ------------------------------------------------------------------

// How far something still is from its resting place: `distance` until its turn
// comes, `delay` frames into the burst, then easing to 0.
static int slide(int distance, int delay) {
  if (s_frame < 0) return 0;
  int t = s_frame - delay;
  if (t < 0) t = 0;
  if (t >= SCROLL_FRAMES) return 0;
  int left = SCROLL_FRAMES - t;
  return distance * left * left / (SCROLL_FRAMES * SCROLL_FRAMES);
}

// ---- Clock -------------------------------------------------------------------

static int clock_fx(void) {
  static const uint8_t MIX[] = { FX_ASSEMBLE, FX_DROP, FX_ROLL, FX_WIPE, FX_BOARD };
  return s_cfg.clockfx != FX_MIX ? s_cfg.clockfx : MIX[(time(NULL) / 60) % ARRAY_LENGTH(MIX)];
}

static void round_dot(GContext *ctx, int x, int y, int w, int h, uint32_t c) {
  if (s_cfg.beads && w == 5) w = 6;
  fill(ctx, x + 1, y, w - 2, h, c);
  fill(ctx, x, y + 1, w, h - 2, c);
}

// The first dot of a digit's top row takes the accent.
static uint32_t dot_colour(int d, int row, int col, uint32_t colour) {
  int r = 0, k = 0;
  while (!BIG_DIGITS[d][r]) r++;
  while (!(BIG_DIGITS[d][r] & (64 >> k))) k++;
  return row == r && col == k ? accent() : colour;
}

// An airport board: every dot of a changing digit blinks at random until its turn
// comes to settle on the new time, left digits a little before right ones.
static void draw_board_digit(GContext *ctx, int d, int x, int y, int px, int py, int build, int seed, uint32_t colour) {
  for (int row = 0; row < 11; row++) {
    for (int col = 0; col < 7; col++) {
      int cell = seed * 100 + row * 7 + col;
      bool on = build < 5 + 2 * seed + hash(cell, 1) % 8 ? hash(cell, build + 2) % 2
                                                       : (BIG_DIGITS[d][row] & (64 >> col)) != 0;
      if (on) round_dot(ctx, x + col * px, y + row * py, px - 1, py - 1, dot_colour(d, row, col, colour));
    }
  }
}

// The digit's dots, moved down by `shift` cells and cut to the cell rows of the
// digit, drawing only those whose left edge is in [from, to).
static void draw_dots(GContext *ctx, int d, int x, int y, int px, int py, int shift, int from, int to, uint32_t colour) {
  for (int row = 0; row < 11; row++) {
    int at = row + shift;
    if (at < 0 || at > 10) continue;
    for (int col = 0; col < 7; col++) {
      int dot = x + col * px;
      if (!(BIG_DIGITS[d][row] & (64 >> col)) || dot < from || dot >= to) continue;
      round_dot(ctx, dot, y + at * py, px - 1, py - 1, dot_colour(d, row, col, colour));
    }
  }
}

// Dot-matrix digits: 7 x 11 cells of px by py, each dot one pixel short of its
// cell. `build` is the burst frame while the digit is changing, -1 otherwise;
// `old` is the digit it replaces, or -1.
static void draw_digit(GContext *ctx, int d, int old, int x, int y, int px, int py, int build, int seed, uint32_t colour) {
  int fx = clock_fx();
  if (fx == FX_BOARD && build >= 0 && build < BOARD_FRAMES) {
    draw_board_digit(ctx, d, x, y, px, py, build, seed, colour);
    return;
  }
  bool moving = fx != FX_BOARD && build >= 0 && build < (fx == FX_ASSEMBLE ? BUILD_FRAMES : CLOCK_FRAMES);
  if (moving && fx == FX_ROLL) {
    // The old digit rolls up and out, the new one follows from below.
    int shift = build * 12 / CLOCK_FRAMES;
    if (old >= 0) draw_dots(ctx, old, x, y, px, py, -shift, 0, SCREEN_W, colour);
    draw_dots(ctx, d, x, y, px, py, 12 - shift, 0, SCREEN_W, colour);
    return;
  }
  if (moving && fx == FX_WIPE) {
    int edge = build * SCREEN_W / CLOCK_FRAMES;
    draw_dots(ctx, d, x, y, px, py, 0, 0, edge, colour);
    if (old >= 0) draw_dots(ctx, old, x, y, px, py, 0, edge + 6, SCREEN_W, colour);
    return;
  }
  for (int row = 0; row < 11; row++) {
    for (int col = 0; col < 7; col++) {
      if (!(BIG_DIGITS[d][row] & (64 >> col))) continue;
      int dx = 0, dy = 0;
      if (moving && fx == FX_ASSEMBLE) {
        // the dots fly in from a scatter
        int h = hash(seed * 100 + row, col);
        int left = BUILD_FRAMES - build;
        if (h % 4 == 0 && build < 2) continue;
        dx = (h % 15 - 7) * left / 3;
        dy = ((h >> 4) % 15 - 7) * left / 3;
      } else if (moving) {
        // Drop: they fall into place, bottom rows first
        int t = build - (col / 2 + (10 - row) / 4);
        if (t < 0) continue;
        int left = t < 5 ? 5 - t : 0;
        dy = -(left * left) * (y + 11 * py) / 25;
      }
      round_dot(ctx, x + col * px + dx, y + row * py + dy, px - 1, py - 1, dot_colour(d, row, col, colour));
    }
  }
}

// The bar that uncovers the new time in the Wipe effect.
static void draw_wipe_bar(GContext *ctx, int x, int w, int y, int h, uint32_t colour) {
  if (clock_fx() != FX_WIPE || s_frame < 0 || s_frame >= CLOCK_FRAMES) return;
  int edge = s_frame * SCREEN_W / CLOCK_FRAMES + 2;
  if (edge >= x && edge < x + w) fill(ctx, edge, y, 3, h, colour);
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
          for (int b = 0; b < 2; b++) round_dot(ctx, x + a * px, cy + b * py, px - 1, py - 1, accent());
        }
      }
      x += cw + sp;
      continue;
    }
    int j = i + offset;
    bool changed = s_build_all || j < 0 || s_prev[j] != s_time[i];
    int old = (j >= 0 && s_prev[j] >= '0' && s_prev[j] <= '9') ? s_prev[j] - '0' : -1;
    draw_digit(ctx, s_time[i] - '0', old, x, y, px, py, changed ? s_frame : -1, i, theme()->fg);
    x += dw + sp;
  }
  draw_wipe_bar(ctx, 0, w, y, 11 * py - 1, accent());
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

// Weather art: big round dots on an 11 x 11 grid, the same dots as the clock.
#define ART_N 11
typedef struct { uint8_t w, h; uint16_t rows[ART_N]; } Art;
static const Art ART_SUN = { 11, 11, { 0x20, 0x222, 0x104, 0x70, 0xF8, 0x6FB, 0xF8, 0x70, 0x104, 0x222, 0x20 } };
static const Art ART_SUN_IN = { 11, 11, { 0x0, 0x0, 0x124, 0x70, 0xF8, 0x1FC, 0xF8, 0x70, 0x124, 0x0, 0x0 } };
static const Art ART_SUNS = { 7, 7, { 0x8, 0x22, 0x1C, 0x5D, 0x1C, 0x22, 0x8 } };
static const Art ART_SUNS_IN = { 7, 7, { 0x0, 0x2A, 0x1C, 0x3E, 0x1C, 0x2A, 0x0 } };
static const Art ART_MOON = { 11, 11, { 0xC0, 0x180, 0x380, 0x780, 0x780, 0x7C0, 0x7C0, 0x7F1, 0x3FE, 0x1FC, 0xF8 } };
static const Art ART_MOONS = { 7, 7, { 0x10, 0x30, 0x70, 0x70, 0x78, 0x3E, 0x1C } };
static const Art ART_CLOUD = { 11, 7, { 0x70, 0xF8, 0x3FC, 0x7FE, 0x7FF, 0x7FF, 0x3FE } };
static const Art ART_SMALL = { 9, 5, { 0x38, 0x7C, 0xFE, 0x1FF, 0xFE } };
static const Art ART_BACK = { 7, 4, { 0x1C, 0x3E, 0x7F, 0x3E } };
static const Art ART_FEST = { 6, 4, { 0xC, 0x1E, 0x3F, 0x1E } };
static const Art ART_BOLT = { 5, 5, { 0x3, 0x6, 0xF, 0x6, 0xC } };

enum { INK_NONE, INK_SUN, INK_MOON, INK_CLOUD, INK_BACK, INK_WATER, INK_WHITE, INK_GREEN, INK_RED, INK_YELLOW, INK_BROWN };
typedef uint8_t Grid[ART_N][ART_N];

static void put(Grid g, int x, int y, int ink) {
  if (x >= 0 && x < ART_N && y >= 0 && y < ART_N) g[y][x] = ink;
}

// Clears a one dot gap round a cell, so that what goes on top stands apart.
static void clear_round(Grid g, int x, int y) {
  for (int j = -1; j <= 1; j++) {
    for (int i = -1; i <= 1; i++) put(g, x + i, y + j, INK_NONE);
  }
}

static void stamp(Grid g, const Art *a, int dx, int dy, int ink, bool keyline) {
  for (int pass = keyline ? 0 : 1; pass < 2; pass++) {
    for (int y = 0; y < a->h; y++) {
      for (int x = 0; x < a->w; x++) {
        if (!(a->rows[y] & (1 << (a->w - 1 - x)))) continue;
        if (pass) put(g, x + dx, y + dy, ink);
        else clear_round(g, x + dx, y + dy);
      }
    }
  }
}

static void star(Grid g, int x, int y, int i, int t) {
  put(g, x, y, INK_WHITE);
  if (t && (t / 4 + i) % 3 == 1) return;   // twinkle
  put(g, x - 1, y, INK_WHITE);
  put(g, x + 1, y, INK_WHITE);
  put(g, x, y - 1, INK_WHITE);
  put(g, x, y + 1, INK_WHITE);
}

// Slanted streaks of rain, `n` of them, from row `top` to the bottom.
static void drops(Grid g, int top, int n, int t) {
  for (int i = 0; i < n; i++) {
    for (int y = top; y < ART_N; y++) {
      if (t && (y - top - t + i * 2 + 640) % 4 == 3) continue;
      put(g, 3 * i + 3 - (y - top) - (n < 3), y, INK_WATER);
    }
  }
}

static void flakes(Grid g, int width, int t) {
  for (int y = 8; y < ART_N; y++) {
    int first = (y - 8 - t / 2 + 640) % 2 ? 3 : 1;
    for (int x = first; x < width; x += 4) put(g, x, y, INK_WHITE);
  }
}

static const char *const TREE[] = { "..Y..", "..G..", ".GGG.", ".GRG.", "GGGGG", "GYGGG", "..B.." };

static int tree_ink(char c, int i, int t) {
  bool swap = (t / 3 + i) & 1;
  if (c == 'G') return INK_GREEN;
  if (c == 'B') return INK_BROWN;
  if (c == 'R') return swap ? INK_YELLOW : INK_RED;
  if (c == 'Y') return swap && i ? INK_RED : INK_YELLOW;
  return INK_NONE;
}

// Fills the grid for one kind of weather. `t` is the animation step; 0 at rest.
static void compose_art(Grid g, int cat, bool night, int t) {
  bool festive = theme()->festive;
  int sway = (t / 4) % 4; if (sway == 3) sway = 1;   // 0 1 2 1
  bool pulse = (t / 3) % 2;
  int body = night ? INK_MOON : INK_SUN;
  const Art *small_body = night ? &ART_MOONS : pulse ? &ART_SUNS_IN : &ART_SUNS;
  // In the Christmas scheme everything moves up and left to make room for the tree.
  const Art *cloud = festive ? &ART_FEST : &ART_CLOUD;
  int lift = festive ? 1 : 0, streaks = festive ? 2 : 3;

  if (cat == WX_CLEAR) {
    if (festive) stamp(g, small_body, 0, 1, body, false);
    else stamp(g, night ? &ART_MOON : pulse ? &ART_SUN_IN : &ART_SUN, 0, 0, body, false);
    if (night) {
      star(g, festive ? 9 : 8, festive ? 1 : 2, 0, t);
    }
  } else if (cat == WX_PARTLY) {
    stamp(g, small_body, festive ? 0 : 4, 0, body, false);
    stamp(g, festive ? &ART_FEST : &ART_SMALL, festive ? sway / 2 : sway, 6, INK_CLOUD, true);
  } else if (cat == WX_SHOWERS) {
    stamp(g, small_body, festive ? 0 : 4, 0, body, false);
    stamp(g, cloud, 0, festive ? 4 : 2, INK_CLOUD, true);
    drops(g, festive ? 8 : 9, streaks, t);
  } else if (cat == WX_CLOUD) {
    stamp(g, &ART_BACK, (festive ? 2 : 4) - sway, 0, INK_BACK, false);
    stamp(g, cloud, 0, festive ? 2 : 3, INK_CLOUD, true);
  } else if (cat == WX_FOG) {
    static const int HALF[] = { 3, 5, 4, 3 };
    for (int i = 0; i < 4; i++) {
      int shift = t ? ((i & 1) ? sway - 1 : 1 - sway) : 0;
      for (int x = 5 - HALF[i]; x <= 5 + HALF[i]; x++) put(g, x + shift, 2 + 2 * i, INK_CLOUD);
    }
  } else {
    stamp(g, cloud, 0, lift, INK_CLOUD, false);
    if (cat == WX_RAIN) drops(g, 8, streaks, t);
    else if (cat == WX_SNOW) flakes(g, festive ? 6 : ART_N, t);
    else if ((t / 2) % 4 != 1) stamp(g, &ART_BOLT, festive ? 0 : 3, 6, INK_SUN, false);
  }

  if (!festive) return;
  // A few flakes of snow in the empty sky, then the tree in the lower right corner.
  if (cat != WX_SNOW) {
    for (int y = 0; y < ART_N; y++) {
      for (int x = 0; x < ART_N; x++) {
        bool alone = true;
        for (int j = -1; j <= 1; j++) {
          for (int i = -1; i <= 1; i++) {
            if (x + i >= 0 && x + i < ART_N && y + j >= 0 && y + j < ART_N && g[y + j][x + i]) alone = false;
          }
        }
        if (alone && hash(x, (y - t / 2 + 640) % ART_N) % 7 == 0) g[y][x] = INK_WHITE;
      }
    }
  }
  for (int pass = 0; pass < 2; pass++) {
    for (int y = 0; y < 7; y++) {
      for (int x = 0; x < 5; x++) {
        int ink = tree_ink(TREE[y][x], y, t);
        if (!ink) continue;
        if (pass) put(g, 6 + x, 4 + y, ink);
        else clear_round(g, 6 + x, 4 + y);
      }
    }
  }
}

// The dots of one kind of weather, `pitch` pixels apart, from (x0, y0).
static void draw_weather_dots(GContext *ctx, int x0, int y0, int pitch, int code) {
  const Theme *th = theme();
  int cat = s_wx.fetched ? wx_category(code & ~NIGHT_BIT) : WX_CLOUD;
  Grid g;
  memset(g, 0, sizeof(g));
  compose_art(g, cat, code & NIGHT_BIT, s_frame < 0 ? 0 : s_frame);
  uint32_t ink[] = { 0, th->sun, th->moon, th->cloud, th->water,
                     th->water, 0xFFFFFF, 0x00AA00, 0xFF0000, 0xFFFF00, 0xAA5500 };
  for (int y = 0; y < ART_N; y++) {
    for (int x = 0; x < ART_N; x++) {
      if (g[y][x]) round_dot(ctx, x0 + x * pitch, y0 + y * pitch, s_cfg.beads ? pitch : pitch - 1, pitch - 1, ink[g[y][x]]);
    }
  }
}

// A 12 x 9 pixel icon drawn with dots of k pixels. `on_sky` icons sit on a sky
// colour, where Paper's dark inks would not show.
static void draw_icon(GContext *ctx, int x, int y, int code, int k, bool on_sky) {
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
  uint32_t cloud = th->cloud, water = th->water;
  if (s_light && !on_sky) {   // darker inks for a light background
    bool mono = s_cfg.theme == THEME_MONO;
    sky = mono ? 0x000000 : (night && cat != WX_STORM) ? 0x5500AA : 0xFF5500;
    cloud = 0x555555;
    water = mono ? 0x555555 : 0x0055AA;
  }
  for (int r = 0; r < ICON_H; r++) {
    for (int i = 0; i < ICON_W; i++) {
      uint16_t bit = 1 << (ICON_W - 1 - i);
      if (icon->cloud[r] & bit) fill(ctx, x + i * k, y + r * k, k, k, cloud);
      else if (icon->sky[r] & bit) fill(ctx, x + i * k, y + r * k, k, k, sky);
      else if (icon->water[r] & bit) fill(ctx, x + i * k, y + r * k, k, k, water);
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

static bool current_weather(int *temp, int *code) {
  if (s_wx.fetched && time(NULL) - s_wx.fetched < 3600) {
    *temp = s_wx.temp;
    *code = s_wx.code;
    return true;
  }
  return hour_at(0, temp, code);
}

// The clock hour `ahead` hours from now, as a label such as "14H".
static void hour_label(int ahead, char *out, size_t size) {
  time_t when = time(NULL) + ahead * 3600;
  int h = localtime(&when)->tm_hour;
  if (!clock_is_24h_style()) { h %= 12; if (h == 0) h = 12; }
  snprintf(out, size, "%dH", h);
}

static void number(char *out, size_t size, bool ok, int value) {
  if (ok) snprintf(out, size, "%d", value);
  else snprintf(out, size, "--");
}

// ---- Time, sunrise and sunset ------------------------------------------------

// How far a scrolling row still is from its resting place.
static int scroll_offset(int w) { return slide(w, 0); }

static void upcase(char *s) {
  for (; *s; s++) if (*s >= 'a' && *s <= 'z') *s -= 32;
}

static void format_clock(time_t when, char *out, size_t size) {
  struct tm *t = localtime(&when);
  int h = t->tm_hour;
  if (!clock_is_24h_style()) { h %= 12; if (h == 0) h = 12; }
  snprintf(out, size, "%d:%02d", h, t->tm_min);
}

// The next sunrise or sunset. `rising` says which; false once the data runs out.
static bool next_sun(int32_t *when, bool *rising) {
  int32_t now = time(NULL);
  for (int i = 0; s_wx.fetched && i < 4; i++) {
    if (s_wx.sun[i] > now) {
      *when = s_wx.sun[i];
      *rising = !(i & 1);
      return true;
    }
  }
  return false;
}

static void left_text(char *out, size_t size) {
  int32_t when; bool rising;
  out[0] = '\0';
  if (!next_sun(&when, &rising)) return;
  int s = when - time(NULL), h = s / 3600 % 100, m = s % 3600 / 60;
  if (h) snprintf(out, size, "%dH%02d", h, m); else snprintf(out, size, "%dM", m);
}

// The stretch of day or night we are in, from the sun times the phone sent.
typedef struct {
  int32_t from, to;
  bool night, known;
} Span;

#define TWILIGHT   2400  // seconds either side of sunrise and sunset

static Span sun_span(int32_t now) {
  Span s = { 0, 0, false, false };
  if (!s_wx.fetched || !s_wx.sun[0]) return s;
  // Before today's sunrise the night began at about yesterday's sunset.
  if (now < s_wx.sun[0]) return (Span){ s_wx.sun[1] - 86400, s_wx.sun[0], true, true };
  for (int i = 0; i < 3; i++) {
    if (now < s_wx.sun[i + 1]) return (Span){ s_wx.sun[i], s_wx.sun[i + 1], i == 1, true };
  }
  return s;
}

static bool s_squeezed;   // a Quick View peek covers the bottom of the screen

// ---- The frame: header, separators, footer -----------------------------------

#define HEADER_H 23   // the date strip, its separator included
#define FOOTER_Y 203  // the separator above the bottom row
#define BOARD_FOOT 191   // the same on the departure board
static int s_board_foot = BOARD_FOOT;   // lower when the departure board is tight

static void rule_h(GContext *ctx, int x, int y, int w) {
  if (s_cfg.lines) fill(ctx, x, y, w, 1, theme()->rule);
}

static void rule_v(GContext *ctx, int x, int y, int h) {
  if (s_cfg.lines) fill(ctx, x, y, 1, h, theme()->rule);
}

// Day and date on the left, the chosen city on the right.
static void draw_header(GContext *ctx, int w, struct tm *t) {
  char day[4], mon[4], date[16], right[16];
  strftime(day, sizeof(day), "%a", t);
  strftime(mon, sizeof(mon), "%b", t);
  upcase(day);
  upcase(mon);
  int off = scroll_offset(w);
  if (s_city[0]) {
    snprintf(date, sizeof(date), "%s %d", day, t->tm_mday);
    int icon = connection_service_peek_pebble_app_connection() ? 0 : 18;
    int room = (w - 8 - text_width(date, 2) - 10 - icon + 2) / 12;   // whole letters that fit
    snprintf(right, sizeof(right), "%.*s", room < 0 ? 0 : room, s_city);
    text_right(ctx, w - 4 - off - icon, 4, right, 2, theme()->dim);
  } else {
    snprintf(date, sizeof(date), "%s %d %s", day, t->tm_mday, mon);
  }
  text(ctx, 4 - off, 4, date, 2, theme()->fg);
  rule_h(ctx, 0, HEADER_H - 1, w);
}

// ---- Rain, UV and air quality ------------------------------------------------

// The reading for a weather row, or -1 without a recent one. Rain is the highest
// chance in this hour and the two after it.
static int outlook(int row) {
  time_t now = time(NULL);
  if (row == ROW_AQI) return s_extra.aqi_at && now - s_extra.aqi_at < 3 * 3600 ? s_extra.aqi : -1;
  int at = s_extra.base && now >= s_extra.base ? (int)((now - s_extra.base) / 3600) : HOURLY;
  if (at >= HOURLY) return -1;
  if ((row == ROW_WIND || row == ROW_GUSTS) && s_extra.wind_unit != s_cfg.wind_unit) return -1;
  const uint8_t *hours = row == ROW_UV ? s_extra.uv : row == ROW_WIND ? s_extra.wind
      : row == ROW_GUSTS ? s_extra.gusts : s_extra.rain;
  if (hours[at] == 255) return -1;
  int most = hours[at];
  for (int i = at + 1; row == ROW_RAIN && i < HOURLY && i < at + 3; i++) {
    if (hours[i] != 255 && hours[i] > most) most = hours[i];
  }
  return most;
}

static void outlook_text(int row, char *out, size_t size) {
  int v = outlook(row);
  if (v < 0) snprintf(out, size, "--");
  else snprintf(out, size, row == ROW_RAIN ? "%d%%" : "%d", v);
}

// Aura's ramps: blue deepening with the chance of rain, the WHO bands for UV, the
// European air quality bands with blue as best, and the Beaufort bands for wind.
static uint32_t outlook_colour(int row, int v) {
  if (s_cfg.theme == THEME_MONO) return theme()->fg;
  if (v < 0) return theme()->dim;
  if (row == ROW_RAIN) {
    if (v < 20) return s_light ? 0x55AAFF : 0xAAFFFF;
    if (v < 50) return s_light ? 0x0055AA : 0x55AAFF;
    if (v < 80) return 0x0055FF;
    return s_light ? 0x0000AA : 0x5555FF;
  }
  uint32_t yellow = s_light ? 0xFFAA00 : 0xFFFF00;
  if (row == ROW_UV) {
    return v < 3 ? 0x00AA00 : v < 6 ? yellow : v < 8 ? 0xFF5500 : v < 11 ? 0xFF0000 : 0xAA00FF;
  }
  if (row == ROW_AQI) {
    return v < 20 ? 0x00AAFF : v < 40 ? 0x00AA00 : v < 60 ? yellow : v < 80 ? 0xFF0000 : v < 100 ? 0xAA0000 : 0xAA00FF;
  }
  int kmh = s_cfg.wind_unit == 1 ? v * 161 / 100 : s_cfg.wind_unit == 2 ? v * 36 / 10 : v;
  return kmh < 12 ? (s_light ? 0x55AAAA : 0xAAFFFF) : kmh < 20 ? (s_light ? 0x00AA55 : 0x55FFAA) : kmh < 29 ? 0x00AA00
      : kmh < 39 ? yellow : kmh < 50 ? 0xFF5500 : kmh < 62 ? 0xFF5555 : kmh < 89 ? 0xFF0000 : kmh < 118 ? 0xAA0055 : 0xAA00FF;
}

// Kilometres or miles, as the watch is set.
static const char *distance_unit(void) {
#if defined(PBL_HEALTH)
  if (health_service_get_measurement_system_for_display(HealthMetricWalkedDistanceMeters)
      == MeasurementSystemImperial) return "MI";
#endif
  return "KM";
}

static int walked_metres(void) {
#if defined(PBL_HEALTH)
  return (int)health_service_sum_today(HealthMetricWalkedDistanceMeters);
#else
  return 0;
#endif
}

// The value of the steps, heart, distance or battery row.
static void extra_value(char *out, size_t size) {
  snprintf(out, size, "--");
  switch (s_cfg.row) {
#if defined(PBL_HEALTH)
    case ROW_STEPS:
      snprintf(out, size, "%d", (int)health_service_sum_today(HealthMetricStepCount));
      break;
    case ROW_HEART: {
      int hr = (int)health_service_peek_current_value(HealthMetricHeartRateBPM);
      if (hr > 0) snprintf(out, size, "%d", hr);
      break;
    }
    case ROW_DISTANCE: {
      // tenths, rounded down; past 100 the decimal goes
      int metres = walked_metres();
      int tenths = *distance_unit() == 'M' ? (int)((int64_t)metres * 10 / 1609) : metres / 100;
      if (tenths < 1000) snprintf(out, size, "%d.%d", tenths / 10, tenths % 10);
      else snprintf(out, size, "%d", tenths / 10);
      break;
    }
#endif
    case ROW_BATTERY:
      snprintf(out, size, "%d%%", battery_state_service_peek().charge_percent);
      break;
    case ROW_RAIN:
    case ROW_UV:
    case ROW_AQI:
    case ROW_WIND:
    case ROW_GUSTS:
      outlook_text(s_cfg.row, out, size);
      break;
  }
}

// The bottom row of Classic and Ramp.
// Shoe, battery, heart, map pin, drop, sun, leaf, wind and windsock, 7 x 6 pixels, in the order of the ROW_ enum.
static const uint8_t ROW_ICONS[9][6] = {
  { 0x00, 0x60, 0x70, 0x7E, 0x7F, 0x7F },
  { 0x00, 0x7E, 0x43, 0x5B, 0x43, 0x7E },
  { 0x36, 0x7F, 0x7F, 0x3E, 0x1C, 0x08 },
  { 0x1C, 0x36, 0x36, 0x1C, 0x08, 0x08 },
  { 0x08, 0x08, 0x1C, 0x3E, 0x3E, 0x1C },
  { 0x49, 0x1C, 0x7F, 0x1C, 0x49, 0x00 },
  { 0x03, 0x0F, 0x1E, 0x3E, 0x2C, 0x40 },
  { 0x0C, 0x02, 0x7C, 0x00, 0x7E, 0x01 },
  { 0x70, 0x7C, 0x7F, 0x7C, 0x40, 0x40 },
};

// The eight ways the wind can blow, clockwise from north.
static const uint8_t ARROWS[8][6] = {
  { 0x18, 0x3C, 0x7E, 0x18, 0x18, 0x18 },
  { 0x1F, 0x07, 0x0F, 0x1D, 0x38, 0x70 },
  { 0x04, 0x06, 0x7F, 0x7F, 0x06, 0x04 },
  { 0x70, 0x38, 0x1D, 0x0F, 0x07, 0x1F },
  { 0x18, 0x18, 0x18, 0x7E, 0x3C, 0x18 },
  { 0x07, 0x0E, 0x5C, 0x78, 0x70, 0x7C },
  { 0x10, 0x30, 0x7F, 0x7F, 0x30, 0x10 },
  { 0x7C, 0x70, 0x78, 0x5C, 0x0E, 0x07 },
};

// A row's symbol. Wind's is an arrow pointing where it blows, when that is known.
static const uint8_t *row_glyph(int row) {
  if (row == ROW_WIND && outlook(ROW_WIND) >= 0) {
    int dir = s_extra.wind_dir[(int)((time(NULL) - s_extra.base) / 3600)];
    if (dir >= 1 && dir <= 8) return ARROWS[dir - 1];
  }
  return ROW_ICONS[row - ROW_STEPS];
}

static void draw_row_icon(GContext *ctx, int row, int x, int y, int k, uint32_t ink) {
  const uint8_t *glyph = row_glyph(row);
  for (int r = 0; r < 6; r++) {
    for (int i = 0; i < 7; i++) {
      if (glyph[r] & (0x40 >> i)) fill(ctx, x + i * k, y + r * k, k, k, ink);
    }
  }
}

// Three weather readings side by side, each a symbol and its value.
static void draw_three(GContext *ctx, int w, int y, int k) {
  int off = scroll_offset(w), cw = w / 3;
  int ty = y + (7 * k - 14) / 2;   // always the small digits: three have to fit
  for (int i = 0; i < 3; i++) {
    char value[12];
    outlook_text(s_cfg.slot[i], value, sizeof(value));
    int x = i * cw + (cw - (14 + 5 + text_width(value, 2))) / 2 + off;
    draw_row_icon(ctx, s_cfg.slot[i], x, ty + 1, 2, outlook_colour(s_cfg.slot[i], outlook(s_cfg.slot[i])));
    text(ctx, x + 19, ty, value, 2, theme()->fg);
    // from the line above to the screen's edge, in step with the hourly columns
    if (i) rule_v(ctx, i * cw - 1, k == 3 ? s_board_foot + 1 : FOOTER_Y + 1, 40);
  }
}

// A sun on the horizon, then an arrow down for sunset or up for sunrise: 13 x 6.
static const uint16_t SUN_ICONS[2][6] = {
  { 0x0204, 0x0884, 0x0704, 0x0F95, 0x0F8E, 0x1FC4 },
  { 0x0204, 0x088E, 0x0715, 0x0F84, 0x0F84, 0x1FC4 },
};

// Sunrise or sunset, steps, battery, heart rate or distance as an icon and value, centred, or as an icon, a
// line of dots and the value. `y` and `k` place the value's text. The dots run
// to 10,000 steps, a full battery, from 40 to 180 beats a minute, or the step goal at
// 0.75 m a step.
static void draw_row_value(GContext *ctx, int w, int y, int k) {
  const Theme *th = theme();
  if (s_cfg.row == ROW_THREE) { draw_three(ctx, w, y, k); return; }
  bool sun = s_cfg.row == ROW_SUN, rising = false;
  char value[12], rest[12] = "";
  extra_value(value, sizeof(value));
  int32_t when;
  if (sun && next_sun(&when, &rising)) {
    format_clock(when, value, sizeof(value));
    left_text(rest, sizeof(rest));
  }
  bool sky = s_cfg.row >= ROW_RAIN;
  uint32_t ink = s_cfg.theme == THEME_MONO ? th->fg
      : sky ? outlook_colour(s_cfg.row, outlook(s_cfg.row))
      : sun ? (s_light ? 0xFF5500 : 0xFFAA00)
      : s_cfg.row == ROW_HEART ? (s_light ? 0xAA0055 : 0xFF0055)
      : s_cfg.row == ROW_STEPS ? (s_light ? 0x00AA00 : 0x55FF55)
      : s_cfg.row == ROW_DISTANCE ? (s_light ? 0x5500AA : 0xAA55FF)
      : (s_light ? 0x0055AA : 0x55AAFF);
  int off = scroll_offset(w), x = 4, icon_y = y + (7 * k - 6 * k) / 2;
  const char *word = s_cfg.row == ROW_STEPS ? "STEPS" : s_cfg.row == ROW_HEART ? "BPM"
      : s_cfg.row == ROW_DISTANCE ? distance_unit()
      : s_cfg.row == ROW_RAIN ? "RAIN" : s_cfg.row == ROW_UV ? "UV" : s_cfg.row == ROW_AQI ? "AQI"
      : s_cfg.row == ROW_WIND || s_cfg.row == ROW_GUSTS ? (s_cfg.wind_unit == 1 ? "MPH" : s_cfg.wind_unit == 2 ? "M/S" : "KM/H")
      : sun ? rest : "";
  // the sun is wide, so it stays small under the board's larger digits
  int cols = sun ? 13 : 7, ik = sun ? 2 : k;
  if (sun) icon_y = y + (7 * k - 6 * ik) / 2;
  // the dotted row has no room for a separate word, so the unit joins the value
  if (s_cfg.row_style && s_cfg.row == ROW_DISTANCE) strncat(value, word, sizeof(value) - strlen(value) - 1);
  if (!s_cfg.row_style) {
    int need = cols * ik + 8 + text_width(value, k);
    if (*word && need + 8 + text_width(word, 2) > w - 4) word = "";   // no room for the time left
    x = (w - (need + (*word ? 8 + text_width(word, 2) : 0))) / 2;
  }
  for (int r = 0; r < 6; r++) {
    for (int i = 0; i < cols; i++) {
      bool on = sun ? SUN_ICONS[rising][r] & (0x1000 >> i) : row_glyph(s_cfg.row)[r] & (0x40 >> i);
      if (on) fill(ctx, x + off + i * ik, icon_y + r * ik, ik, ik, ink);
    }
  }
  if (!s_cfg.row_style) {
    x += cols * ik + 8;
    text(ctx, x + off, y, value, k, th->fg);
    if (*word) text(ctx, x + off + text_width(value, k) + 8, y + 7 * (k - 2), word, 2, th->dim);
    return;
  }
  Span span = sun_span(time(NULL));
  int share = sun ? (span.known && span.to > span.from ? (int)((int64_t)(time(NULL) - span.from) * 100 / (span.to - span.from)) : 0)
      : s_cfg.row == ROW_STEPS ? atoi(value) * 100 / s_cfg.step_goal
      : s_cfg.row == ROW_HEART ? (atoi(value) - 40) * 100 / 140
      : s_cfg.row == ROW_DISTANCE ? (int)((int64_t)walked_metres() * 100 / (s_cfg.step_goal * 3 / 4))
      : s_cfg.row == ROW_UV ? atoi(value) * 100 / 11
      // the dots end at a gale
      : s_cfg.row == ROW_WIND || s_cfg.row == ROW_GUSTS ? atoi(value) * 100 / (s_cfg.wind_unit == 1 ? 55 : s_cfg.wind_unit == 2 ? 25 : 89)
      : atoi(value);
  text_right(ctx, w - 4 + off, y, value, k, th->fg);
  int from = x + cols * ik + 8, to = w - 4 - text_width(value, k) - 8;
  int cells = (to - from + 2) / 7;
  int start = from + (to - from - (cells * 7 - 2)) / 2;
  for (int i = 0; i < cells; i++) {
    round_dot(ctx, start + off + i * 7, y + (7 * k - 5) / 2, 5, 5,
              i * 100 < share * cells ? ink : s_light ? 0xAAAAAA : th->rule);
  }
}

static void draw_footer(GContext *ctx, int w) {
  rule_h(ctx, 0, FOOTER_Y, w);
  draw_row_value(ctx, w, 209, 2);
}

// ---- The sky -----------------------------------------------------------------

static bool sky_is_coloured(void) { return s_cfg.theme == 0; }

// One flat colour for the weather and the hour. Aura and Paper paint it; the
// other schemes keep their own panel colour.
static uint32_t sky_colour(bool have, int code) {
  if (!sky_is_coloured()) return theme()->panel;
  int32_t now = time(NULL);
  Span span = sun_span(now);
  int cat = have ? wx_category(code & ~NIGHT_BIT) : WX_CLEAR;
  bool night = have ? (code & NIGHT_BIT) != 0 : span.night;
  if (cat == WX_RAIN || cat == WX_SHOWERS || cat == WX_STORM || cat == WX_FOG) return 0x555555;
  if (cat == WX_SNOW) return 0x5555AA;
  if (span.known && (now - span.from < TWILIGHT || span.to - now < TWILIGHT)) return 0xAA5500;
  if (night) return 0x000055;
  return cat == WX_CLOUD ? 0x5555AA : 0x0055AA;
}

static bool inside(GRect r, int x, int y) {
  return x >= r.origin.x && x < r.origin.x + r.size.w && y >= r.origin.y && y < r.origin.y + r.size.h;
}

// Stars on a clear night, rain or snow when it falls, within `area` and outside
// every rectangle of `keep`. `t` is the animation step.
static void draw_sky_weather(GContext *ctx, GRect area, int code, int t, const GRect *keep, int kept) {
  int cat = wx_category(code & ~NIGHT_BIT);
  bool stars = (code & NIGHT_BIT) && (cat == WX_CLEAR || cat == WX_PARTLY);
  bool rain = cat == WX_RAIN || cat == WX_SHOWERS || cat == WX_STORM;
  bool snow = cat == WX_SNOW || theme()->festive;
  if (!stars && !rain && !snow) return;
  int n = stars ? 14 : cat == WX_SHOWERS ? 12 : 24;
  for (int i = 0; i < n; i++) {
    if (stars && !snow && t && (i + t / 3) % 4 == 0) continue;   // twinkle
    int x = area.origin.x + 2 + hash(i, 7) % (area.size.w - 8);
    int y = area.origin.y + 2 + (hash(i, 9) + t * (rain ? 6 : snow ? 2 : 0)) % (area.size.h - 9);
    bool clear = true;
    for (int k = 0; k < kept; k++) {
      if (inside(keep[k], x, y) || inside(keep[k], x + 4, y + 6)) clear = false;
    }
    if (!clear) continue;
    if (rain) {
      fill(ctx, x + 2, y, 2, 3, theme()->water);
      fill(ctx, x, y + 4, 2, 3, theme()->water);
    } else {
      round_dot(ctx, x, y, stars && i % 3 == 0 ? 3 : 4, stars && i % 3 == 0 ? 3 : 4, 0xFFFFFF);
    }
  }
}

// ---- Classic -----------------------------------------------------------------

// The clock first, then the sky with its art beside now and the next hours.
static void draw_classic_layout(GContext *ctx, int w, int h, struct tm *t) {
  const Theme *th = theme();
  bool row = s_cfg.row != ROW_OFF && !s_squeezed;
  int top = s_cfg.date ? HEADER_H : 0, bottom = row ? FOOTER_Y : h;
  int py = s_squeezed || (s_cfg.date && row) ? 7 : 8;
  int clock_y = top + 5, split = clock_y + 11 * py + 4;
  int room = bottom - split - 1;

  int now = 0, code = 0;
  bool have = current_weather(&now, &code);
  GRect sky = GRect(0, split + 1, 84, room);
  fill(ctx, sky.origin.x, sky.origin.y, sky.size.w, sky.size.h, sky_colour(have, code));
  if (have) {
    int pitch = (room < 84 ? room : 84) / ART_N;
    int ax = (84 - ART_N * pitch + 1) / 2, ay = split + 1 + (room - ART_N * pitch + 1) / 2;
    if ((code & NIGHT_BIT) && wx_category(code & ~NIGHT_BIT) == WX_CLEAR) {
      GRect art = GRect(ax - 2, ay - 2, ART_N * pitch + 4, ART_N * pitch + 4);
      draw_sky_weather(ctx, sky, code, s_frame < 0 ? 0 : s_frame, &art, 1);
    }
    draw_weather_dots(ctx, ax, ay, pitch, code);
  } else {
    text(ctx, (84 - text_width("--", 3)) / 2, split + 1 + (room - 21) / 2, "--", 3, 0xAAAAAA);
  }

  int rows = 1 + (s_cfg.hours == 1 || s_squeezed ? 1 : 2);
  int rh = room / rows;
  char buf[8], label[8];
  for (int i = 0; i < rows; i++) {
    int temp = now, c = code;
    bool ok = i ? hour_at(i, &temp, &c) : have;
    int y = split + 1 + i * rh, mid = y + rh / 2;
    int move = i ? slide(w - 82, 2 * i) : 0;
    number(buf, sizeof(buf), ok, temp);
    if (i) hour_label(i, label, sizeof(label));
    else snprintf(label, sizeof(label), "NOW");
    int k = i ? 3 : 4;
    if (text_width(buf, k) > (i ? 48 : 60)) k--;
    text(ctx, 87 + move, mid - 7, label, 2, i ? th->dim : th->fg);
    if (i && ok) draw_icon(ctx, 124 + move, mid - 9, c, 2, false);
    text_right(ctx, w - 3 + move, mid - 7 * k / 2, buf, k, ok ? temp_color(temp) : th->dim);
    if (i) rule_h(ctx, 85, y, w - 85);
  }

  rule_h(ctx, 0, split, w);
  rule_v(ctx, 84, split, bottom - split);
  if (row) draw_footer(ctx, w);
  if (s_cfg.date) draw_header(ctx, w, t);
  draw_clock(ctx, w, clock_y, 6, py);   // last, so flying pixels pass over the rest
}

// ---- Sun path ----------------------------------------------------------------

#define ARC_RX     76

static void draw_tree(GContext *ctx, int x, int bottom, int t) {
  static const uint32_t INK[] = { 0x00AA00, 0xAA5500, 0xFF0000, 0xFFFF00 };
  for (int r = 0; r < 7; r++) {
    for (int i = 0; i < 5; i++) {
      int ink = tree_ink(TREE[r][i], r, t);
      if (!ink) continue;
      int c = ink == INK_GREEN ? 0 : ink == INK_BROWN ? 1 : ink == INK_RED ? 2 : 3;
      round_dot(ctx, x - 8 + i * 4, bottom - 28 + r * 4, 4, 4, INK[c]);
    }
  }
}

static void arc_point(int share, int base, int ry, int *x, int *y) {
  int32_t a = TRIG_MAX_ANGLE / 2 - (TRIG_MAX_ANGLE / 2) * share / 100;
  *x = 100 + cos_lookup(a) * ARC_RX / TRIG_MAX_RATIO;
  *y = base - sin_lookup(a) * ry / TRIG_MAX_RATIO;
}

// A rayed sun or a crescent moon, centred on the arc.
static void draw_body(GContext *ctx, int cx, int cy, bool night, int t) {
  const Theme *th = theme();
  int pulse = (t / 3) % 2;
  // with the date row on, a smaller sun stays clear of the temperature
  bool small = s_cfg.date;
  for (int j = -12; j <= 12; j++) {
    int run = 0;   // lit pixels not painted yet, so each stretch takes one fill
    for (int i = -12; i <= 13; i++) {
      int r2 = i * i + j * j;
      bool lit = false;
      if (i > 12) {
        // past the edge: only to paint the last run
      } else if (night) {
        lit = r2 <= 56 && (i - 4) * (i - 4) + (j + 3) * (j + 3) > 42;
      } else {
        bool disc = r2 <= (small ? 20 : 36);
        bool ray = r2 >= (small ? 36 + pulse * 13 : 64 + pulse * 17) && r2 <= (small ? 50 + pulse * 15 : 110 + pulse * 26) && (i == 0 || j == 0 || abs(i) == abs(j));
        lit = disc || ray;
      }
      if (lit) {
        run++;
      } else if (run) {
        fill(ctx, cx + i - run, cy + j, run, 1, night ? th->moon : th->sun);
        run = 0;
      }
    }
  }
}

#define SKY_END    93    // the separator under the sky

static void draw_sun_path(GContext *ctx, int w) {
  int32_t now = time(NULL);
  Span span = sun_span(now);
  int temp = 0, code = 0;
  bool have = current_weather(&temp, &code);
  int t = s_frame < 0 ? 0 : s_frame;
  const Theme *th = theme();
  // text on the sky is white, whatever the scheme's background
  uint32_t ink = s_light ? 0xFFFFFF : th->fg;
  uint32_t lit = span.night ? th->moon : th->sun;

  int top = s_cfg.date ? HEADER_H : 0;
  // With the bottom row off the sun times go too, and the arc takes their room.
  bool times = s_cfg.row != ROW_OFF;
  int base = times ? 69 : 84, ry = base - top - 8;
  int k = s_cfg.date ? 3 : 4, icon_k = s_cfg.date ? 2 : 3;

  char buf[8];
  number(buf, sizeof(buf), have, temp);
  bool icon = have && wx_category(code & ~NIGHT_BIT) != WX_CLEAR;   // the arc already shows a clear sky
  int icon_w = icon ? ICON_W * icon_k + 6 : 0;
  int x = (w - icon_w - text_width(buf, k)) / 2;
  int y = base - 7 * k - 1;

  fill(ctx, 0, top, w, SKY_END - top, sky_colour(have, code));
  int share = 0;
  if (span.known && span.to > span.from) share = (int)((int64_t)(now - span.from) * 100 / (span.to - span.from));
  int bx = 0, by = 0;
  if (span.known) arc_point(share, base, ry, &bx, &by);
  if (have) {
    GRect keep[] = { GRect(x - 4, y - 4, icon_w + text_width(buf, k) + 8, 7 * k + 8),
                     GRect(0, times ? 72 : SKY_END, w, 18),   // the sun times and the time left
                     GRect(bx - 10, by - 10, 20, 20) };
    draw_sky_weather(ctx, GRect(0, top, w, SKY_END - top), code, t, keep, 3);
  }

  for (int i = 0; i <= 100; i += 4) {
    int ax, ay;
    arc_point(i, base, ry, &ax, &ay);
    round_dot(ctx, ax - 2, ay - 2, 4, 4, (span.known && i <= share) ? lit : 0xAAAAAA);
  }

  if (icon) draw_icon(ctx, x, y + (7 * k - ICON_H * icon_k) / 2, code, icon_k, true);
  text(ctx, x + icon_w, y, buf, k, ink);
  if (th->festive && x >= 48 && (!span.known || share > 30)) draw_tree(ctx, 34, base, t);
  if (span.known) draw_body(ctx, bx, by, span.night, t);

  if (times) {
    char from[8] = "--", to[8] = "--", rest[12] = "";
    if (span.known) {
      format_clock(span.from, from, sizeof(from));
      format_clock(span.to, to, sizeof(to));
      left_text(rest, sizeof(rest));
    }
    text(ctx, 4, 75, from, 2, ink);
    text_right(ctx, w - 4, 75, to, 2, ink);
    text(ctx, (w - text_width(rest, 2)) / 2, 75, rest, 2, 0xAAAAAA);
  }
  rule_h(ctx, 0, SKY_END, w);
}

// ---- Columns -----------------------------------------------------------------

#define COLUMNS_Y  178   // the separator above the hourly columns

static void draw_columns(GContext *ctx, int w, int top, bool extra) {
  const Theme *th = theme();
  int hours = s_cfg.hours;
  if (extra && hours > 2) hours = 2;   // steps, battery or heart take a column
  int n = hours + (extra ? 1 : 0);
  int cw = w / n;
  char buf[12], label[8];

  rule_h(ctx, 0, top, w);
  // Sun path has no bottom row: the three readings take the hours' place.
  if (extra && s_cfg.row == ROW_THREE) {
    for (int i = 0; i < 3; i++) {
      int x = i * (w / 3), dy = slide(60, 2 * i);
      if (i) rule_v(ctx, x - 1, top, 50);
      outlook_text(s_cfg.slot[i], buf, sizeof(buf));
      draw_row_icon(ctx, s_cfg.slot[i], x + (w / 3 - 21) / 2, top + 6 + dy, 3,
                    outlook_colour(s_cfg.slot[i], outlook(s_cfg.slot[i])));
      text(ctx, x + (w / 3 - text_width(buf, 3)) / 2, top + 27 + dy, buf, 3, theme()->fg);
    }
    return;
  }
  if (n == 1) {
    // A single hour takes the whole width: label, large icon, large temperature.
    int temp = 0, code = 0;
    bool ok = hour_at(1, &temp, &code);
    int dy = slide(60, 0);
    number(buf, sizeof(buf), ok, temp);
    hour_label(1, label, sizeof(label));
    int lead = text_width(label, 2) + 10 + (ok ? ICON_W * 3 + 12 : 0);
    int k = lead + text_width(buf, 5) > w - 8 ? 4 : 5;
    int x = (w - lead - text_width(buf, k)) / 2;
    text(ctx, x, top + 18 + dy, label, 2, th->dim);
    if (ok) draw_icon(ctx, x + text_width(label, 2) + 10, top + 12 + dy, code, 3, false);
    text(ctx, x + lead, top + 26 - 7 * k / 2 + dy, buf, k, ok ? temp_color(temp) : th->dim);
    return;
  }

  for (int i = 0; i < n; i++) {
    int x = i * cw, dy = slide(60, 2 * i);
    int temp = 0, code = 0;
    bool hour = i < hours;
    bool ok = hour && hour_at(i + 1, &temp, &code);
    if (i) rule_v(ctx, x - 1, top, 50);
    if (hour) {
      hour_label(i + 1, label, sizeof(label));
      text(ctx, x + 2, top + 7 + dy, label, 2, th->dim);
      if (ok) draw_icon(ctx, x + cw - 26, top + 5 + dy, code, 2, false);
      number(buf, sizeof(buf), ok, temp);
    } else {
      const char *name = s_cfg.row == ROW_STEPS ? "STEPS" : s_cfg.row == ROW_HEART ? "HEART"
          : s_cfg.row == ROW_DISTANCE ? distance_unit()
          : s_cfg.row == ROW_RAIN ? "RAIN" : s_cfg.row == ROW_UV ? "UV" : s_cfg.row == ROW_AQI ? "AQI"
          : s_cfg.row == ROW_WIND ? "WIND" : s_cfg.row == ROW_GUSTS ? "GUST" : "BATT";
      text(ctx, x + (cw - text_width(name, 2)) / 2, top + 7 + dy, name, 2, th->dim);
      extra_value(buf, sizeof(buf));
    }
    int k = text_width(buf, 3) > cw - 4 ? 2 : 3;
    text(ctx, x + (cw - text_width(buf, k)) / 2, top + (k == 3 ? 26 : 30) + dy, buf, k,
         !hour ? th->fg : ok ? temp_color(temp) : th->dim);
  }
}

static void draw_sun_layout(GContext *ctx, int w, struct tm *t) {
  draw_sun_path(ctx, w);
  if (s_cfg.date) draw_header(ctx, w, t);
  if (!s_squeezed) draw_columns(ctx, w, COLUMNS_Y, s_cfg.row >= ROW_STEPS);
  draw_clock(ctx, w, s_squeezed ? 99 : 98, 6, s_squeezed ? 6 : 7);   // last, so flying pixels pass over the rest
}

// ---- Ramp --------------------------------------------------------------------

// The clock first, then now and the next hours, one compartment each, with bars
// whose height and colour follow the temperature.
static void draw_ramp_layout(GContext *ctx, int w, int h, struct tm *t) {
  const Theme *th = theme();
  int temps[4] = { 0 }, codes[4] = { 0 };
  bool ok[4];
  int n = s_cfg.hours + 1;
  ok[0] = current_weather(&temps[0], &codes[0]);
  int lo = 1000, hi = -1000;
  for (int i = 0; i < n; i++) {
    if (i) ok[i] = hour_at(i, &temps[i], &codes[i]);
    if (!ok[i]) continue;
    if (temps[i] < lo) lo = temps[i];
    if (temps[i] > hi) hi = temps[i];
  }
  // A few degrees of spread shouldn't look like a cliff.
  int span = hi - lo < 8 ? 8 : hi - lo;

  bool row = s_cfg.row != ROW_OFF && !s_squeezed;
  int top = s_cfg.date ? HEADER_H : 0, bottom = row ? FOOTER_Y : h;
  int py = s_cfg.date || s_squeezed ? 7 : 8;
  int clock_y = top + 5, split = clock_y + 11 * py + 4;
  // Beads are the clock's 6 x 6 dot, so each row of a bar needs one more pixel.
  int step = s_cfg.beads ? 7 : 6;
  int base = bottom - 20, most = (base - (split + 41)) / step;
  if (most < 2) most = 2;

  int cw = w / n;
  char buf[12], label[8];
  for (int i = 0; i < n; i++) {
    int x = i * cw, mid = x + cw / 2;
    number(buf, sizeof(buf), ok[i], temps[i]);
    if (ok[i]) draw_icon(ctx, mid - ICON_W, split + 5, codes[i], 2, false);
    text(ctx, mid - text_width(buf, 2) / 2, split + 25, buf, 2, ok[i] ? temp_color(temps[i]) : th->dim);
    int rows = ok[i] ? 2 + (temps[i] - lo) * (most - 2) / span : 1;
    rows -= slide(rows, 2 * i);
    int cells = n == 2 ? 8 : (cw - 6) / 6, bx = mid - cells * 3;
    // The top dots are the temperature itself; up to three rows below are 2 degrees colder each.
    for (int r = 0; r < rows && !s_squeezed; r++) {
      int under = rows - 1 - r;
      uint32_t dot = !ok[i] ? th->rule : s_cfg.theme == THEME_MONO ? th->temp : ramp_color(celsius(temps[i]) - (under < 3 ? 2 * under : 6));
      if (ok[i] && !under) dot = temp_color(temps[i]);   // the same colour as the number
      for (int col = 0; col < cells; col++) round_dot(ctx, bx + col * 6, base - (r + 1) * step, 5, step - 1, dot);
    }
    if (i) hour_label(i, label, sizeof(label));
    else snprintf(label, sizeof(label), "NOW");
    text(ctx, mid - text_width(label, 2) / 2, bottom - 17, label, 2, i ? th->dim : th->fg);
    if (i) rule_v(ctx, x - 1, split, bottom - split);
  }

  rule_h(ctx, 0, split, w);
  if (row) draw_footer(ctx, w);
  if (s_cfg.date) draw_header(ctx, w, t);
  draw_clock(ctx, w, clock_y, 6, py);
}

// ---- Departure board ---------------------------------------------------------


// The clock first, then now and the next hours as the rows of a timetable.
static void draw_board_layout(GContext *ctx, int w, int h, struct tm *t) {
  const Theme *th = theme();
  bool row = s_cfg.row != ROW_OFF && !s_squeezed;
  int top = s_cfg.date ? HEADER_H : 0, bottom = row ? BOARD_FOOT : h;
  int py = s_cfg.date || s_squeezed ? 7 : 8;
  int clock_y = top + 5, split = clock_y + 11 * py + 4;
  int room = bottom - split - 1;
  int rows = 1 + s_cfg.hours;
  // Three hours and the bottom row do not fit at the usual spacing: the clock closes up, the
  // timetable rows get lower and so does the bottom row.
  bool tight = row && !s_squeezed && s_cfg.hours == 3 && room / 26 < rows;
  if (rows > room / 26 && !tight) rows = room / 26;
  int rh = room / rows, first = split + 1, drop = 0, value_y = 200;
  s_board_foot = BOARD_FOOT;
  if (tight) {
    clock_y = top + 3;
    split = clock_y + 11 * py + 2;
    rh = 24;
    first = split;
    drop = 2;   // one clear pixel above and below the letters
    s_board_foot = split + rows * rh;
    value_y = s_board_foot + 1 + (h - s_board_foot - 1 - 21) / 2;
  }

  char buf[8], label[8];
  for (int i = 0; i < rows; i++) {
    int temp = 0, code = 0;
    bool ok = i ? hour_at(i, &temp, &code) : current_weather(&temp, &code);
    int y = first + i * rh, ty = y + (tight ? drop : (rh - 21) / 2);
    int move = slide(w, 2 * i);
    if (i) {
      time_t when = time(NULL) + i * 3600;
      int hour = localtime(&when)->tm_hour;
      if (!clock_is_24h_style()) { hour %= 12; if (hour == 0) hour = 12; }
      snprintf(label, sizeof(label), "%d:00", hour);
      rule_h(ctx, 0, y, w);
    } else {
      snprintf(label, sizeof(label), "NOW");
    }
    number(buf, sizeof(buf), ok, temp);
    text(ctx, 4 + move, ty, label, 3, i ? th->dim : th->fg);
    if (ok) draw_icon(ctx, 106 + move, ty + 1, code, 2, false);
    text_right(ctx, w - 4 + move, ty, buf, 3, ok ? temp_color(temp) : th->dim);
  }

  rule_h(ctx, 0, split, w);
  if (row) {
    rule_h(ctx, 0, s_board_foot, w);
    draw_row_value(ctx, w, value_y, 3);
  }
  if (s_cfg.date) draw_header(ctx, w, t);
  draw_clock(ctx, w, clock_y, 6, py);
}

// ---- Weather station ---------------------------------------------------------

// The day's or night's progress as a line of dots between its two sun times.
static void draw_sun_bar(GContext *ctx, int w) {
  const Theme *th = theme();
  int32_t now = time(NULL);
  Span span = sun_span(now);
  char from[8] = "--", to[8] = "--";
  int share = 0;
  if (span.known) {
    format_clock(span.from, from, sizeof(from));
    format_clock(span.to, to, sizeof(to));
    if (span.to > span.from) share = (int)((int64_t)(now - span.from) * 100 / (span.to - span.from));
  }
  rule_h(ctx, 0, FOOTER_Y, w);
  text(ctx, 4, 209, from, 2, th->fg);
  text_right(ctx, w - 4, 209, to, 2, th->fg);
  int a = 12 + text_width(from, 2), b = w - 12 - text_width(to, 2);
  int cells = (b - a + 2) / 7, x = a + (b - a + 2 - cells * 7) / 2;
  uint32_t lit = span.night ? th->moon : th->sun;
  if (s_light) lit = s_cfg.theme == THEME_MONO ? 0x000000 : span.night ? 0x5500AA : 0xFF5500;   // yellow is lost on white
  for (int i = 0; i < cells; i++) {
    round_dot(ctx, x + i * 7, 213, 5, 5, i * 100 < share * cells ? lit : s_light ? 0xAAAAAA : th->rule);
  }
}

// Current weather on top, the clock, the hours in columns and the sun below.
static void draw_station_layout(GContext *ctx, int w, struct tm *t) {
  const Theme *th = theme();
  bool row = s_cfg.row != ROW_OFF && !s_squeezed;
  int top = s_cfg.date ? HEADER_H : 0;
  int columns = s_squeezed ? layer_get_unobstructed_bounds(s_layer).size.h : row ? 153 : 178;
  int py = row || s_squeezed ? 7 : 8;
  int clock_y = columns - 11 * py - 3, split = clock_y - 5;
  int mid = (top + split) / 2;

  int temp = 0, code = 0;
  bool have = current_weather(&temp, &code);
  char buf[8];
  number(buf, sizeof(buf), have, temp);
  if (s_cfg.station_sky) {   // the same block colour and night stars as Classic
    GRect sky = GRect(0, top, 72, split - top);
    fill(ctx, sky.origin.x, sky.origin.y, sky.size.w, sky.size.h, sky_colour(have, code));
    if (have && (code & NIGHT_BIT) && wx_category(code & ~NIGHT_BIT) == WX_CLEAR) {
      GRect art = GRect(16, mid - 15, 40, 31);
      draw_sky_weather(ctx, sky, code, s_frame < 0 ? 0 : s_frame, &art, 1);
    }
  }
  if (have) draw_icon(ctx, 18, mid - 13, code, 3, s_cfg.station_sky && sky_is_coloured());
  rule_v(ctx, 72, top, split - top);
  text(ctx, 136 - text_width(buf, 5) / 2, mid - 17, buf, 5, have ? temp_color(temp) : th->dim);
  rule_h(ctx, 0, split, w);

  if (!s_squeezed) {
    draw_columns(ctx, w, columns, false);
    if (s_cfg.row == ROW_SUN) draw_sun_bar(ctx, w);
    else if (row) draw_footer(ctx, w);
  }
  if (s_cfg.date) draw_header(ctx, w, t);
  draw_clock(ctx, w, clock_y, 6, py);
}

// ---- Face --------------------------------------------------------------------

// the light window may run past midnight
static bool between(int now, int from, int to) {
  return from <= to ? now >= from && now < to : now >= from || now < to;
}

// The Bluetooth rune, shown while the phone is out of reach.
static void draw_disconnected(GContext *ctx, int w) {
  static const uint8_t RUNE[7] = { 0x04, 0x16, 0x0D, 0x06, 0x0D, 0x16, 0x04 };
  const Theme *th = theme();
  int k = s_cfg.date ? 2 : 1;   // without the date row it has only the corner
  int x = w - 5 * k - (s_cfg.date ? 4 : 0), y = s_cfg.date ? 4 : 0;
  uint32_t ink = s_cfg.theme == THEME_MONO ? th->fg : s_light ? 0xFF0000 : 0xFF5555;
  fill(ctx, x - 1, y, 5 * k + 1, 7 * k, th->bg);
  for (int r = 0; r < 7; r++) {
    for (int i = 0; i < 5; i++) {
      if (RUNE[r] & (16 >> i)) fill(ctx, x + i * k, y + r * k, k, k, ink);
    }
  }
}

static void face_update_proc(Layer *layer, GContext *ctx) {
  GRect b = layer_get_bounds(layer);
  int w = b.size.w, h = b.size.h;
  time_t now = time(NULL);
  struct tm t = *localtime(&now);
  Span span = sun_span(now);
  // automatic is light while the sun is up, and dark until the sun times arrive
  s_light = s_cfg.mode == MODE_LIGHT || (s_cfg.mode == MODE_AUTO && span.known && !span.night) ||
            (s_cfg.mode == MODE_TIMES && between(t.tm_hour * 60 + t.tm_min, s_cfg.light_from, s_cfg.dark_from));

  fill(ctx, 0, 0, w, h, theme()->bg);
  int shown = layer_get_unobstructed_bounds(layer).size.h;
  s_squeezed = shown < h;
  h = shown;
  switch (s_cfg.layout) {
    case LAYOUT_SUN:  draw_sun_layout(ctx, w, &t); break;
    case LAYOUT_RAMP: draw_ramp_layout(ctx, w, h, &t); break;
    case LAYOUT_BOARD: draw_board_layout(ctx, w, h, &t); break;
    case LAYOUT_STATION: draw_station_layout(ctx, w, &t); break;
    default:          draw_classic_layout(ctx, w, h, &t); break;
  }
  if (!connection_service_peek_pebble_app_connection()) draw_disconnected(ctx, w);
}

// ---- Animation ---------------------------------------------------------------

// What the face does while nobody can see it, or the battery is nearly empty.
#define LOW_BATTERY 20   // percent; below this the face stays still

static bool s_focused = true;   // false while a notification or such covers the face
static bool s_asleep;           // Health says I am sleeping

static bool low_battery(void) {
  BatteryChargeState b = battery_state_service_peek();
  return !b.is_plugged && b.charge_percent < LOW_BATTERY;
}

static bool can_animate(void) {
  return s_cfg.animate && s_focused && !s_asleep && !low_battery();
}

static void stop_animation(void) {
  if (s_timer) app_timer_cancel(s_timer);
  s_timer = NULL;
  s_frame = -1;
  s_build_all = false;
}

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
  // Battery saver moves only for a shake, a new setting or the face opening; a new minute
  // just redraws, as in Still.
  if (can_animate() && s_cfg.animate == 2 && !build_all && s_timer) return;   // let a shake finish
  if (!can_animate() || (s_cfg.animate == 2 && !build_all)) {
    stop_animation();
    layer_mark_dirty(s_layer);
    return;
  }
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

// The phone fetches every half hour, but its JS can be suspended, so the watch
// asks as a fallback once the data is a little older than that.
static time_t s_asked;

static void request_weather_if_stale(void) {
  time_t now = time(NULL);
  if (now - s_wx.fetched < 35 * 60 || now - s_asked < 10 * 60) return;
  if (!connection_service_peek_pebble_app_connection()) return;   // nobody to ask
  DictionaryIterator *out;
  if (app_message_outbox_begin(&out) != APP_MSG_OK) return;
  dict_write_uint8(out, MESSAGE_KEY_REQUEST, 1);
  if (app_message_outbox_send() == APP_MSG_OK) s_asked = now;
}

// A request the phone never got is asked again at the next check.
static void outbox_failed_handler(DictionaryIterator *iter, AppMessageResult reason, void *context) {
  s_asked = 0;
}

static void first_request(void *data) { request_weather_if_stale(); }

static void update_sensors(void);

static void read_sleep(void) {
#if defined(PBL_HEALTH)
  s_asleep = health_service_peek_current_activities() & (HealthActivitySleep | HealthActivityRestfulSleep);
#endif
}

static void tick_handler(struct tm *t, TimeUnits units) {
  read_sleep();
  update_sensors();
  set_time();
  animate(false);
  if (t->tm_min % 5 == 0) request_weather_if_stale();
}

// Shake detection from the raw accelerometer. A shake is several sharp changes
// of acceleration in quick succession; walking and raising the wrist stay below
// SHAKE_JOLT or don't repeat fast enough.
#define SHAKE_JOLT      1500   // mG of change between samples, summed over x, y, z
#define SHAKE_JOLTS     3      // this many...
#define SHAKE_WINDOW_MS 800    // ...within this time make a shake
#define SHAKE_REST_MS   1500   // then ignore motion this long
#define SHAKE_BATCH     25     // samples per wake-up: once a second at 25 Hz

static AccelData s_last_sample;
static bool s_listening;   // subscribed to the accelerometer

static void accel_handler(AccelData *data, uint32_t count) {
  static uint64_t first, quiet_until;
  static int jolts;
  for (uint32_t i = 0; i < count; i++) {
    AccelData d = data[i];
    int change = abs(d.x - s_last_sample.x) + abs(d.y - s_last_sample.y) + abs(d.z - s_last_sample.z);
    bool usable = s_last_sample.timestamp && !d.did_vibrate && !s_last_sample.did_vibrate;
    s_last_sample = d;
    if (!usable || d.timestamp < quiet_until || change < SHAKE_JOLT) continue;
    if (!jolts || d.timestamp - first > SHAKE_WINDOW_MS) {
      jolts = 0;
      first = d.timestamp;
    }
    if (++jolts < SHAKE_JOLTS) continue;
    jolts = 0;
    quiet_until = d.timestamp + SHAKE_REST_MS;
    light_enable_interaction();   // the system's own timeout and backlight setting
    animate(true);
  }
}

// The accelerometer runs only while a shake could matter.
static void update_sensors(void) {
  bool want = s_cfg.shake && s_focused && !s_asleep;
  if (want == s_listening) return;
  s_listening = want;
  if (want) {
    s_last_sample = (AccelData){ 0 };   // the old sample would look like a jolt
    accel_data_service_subscribe(SHAKE_BATCH, accel_handler);
    accel_service_set_sampling_rate(ACCEL_SAMPLING_25HZ);
  } else {
    accel_data_service_unsubscribe();
  }
}

// Something covering the face: stop at once, and pick up when it has gone.
static void will_focus(bool in_focus) {
  if (in_focus) return;
  s_focused = false;
  stop_animation();
  update_sensors();
}

static void did_focus(bool in_focus) {
  if (!in_focus) return;
  s_focused = true;
  update_sensors();
  layer_mark_dirty(s_layer);
}

static void connection_handler(bool connected) { layer_mark_dirty(s_layer); }
static void peek_change(AnimationProgress progress, void *context) { layer_mark_dirty(s_layer); }
static void peek_done(void *context) { layer_mark_dirty(s_layer); }

static void battery_handler(BatteryChargeState state) {
  if (s_cfg.row == ROW_BATTERY) layer_mark_dirty(s_layer);
}

// Clay selects arrive as numeric strings, toggles as integers.
static int tuple_int(Tuple *tp) {
  return (tp->type == TUPLE_CSTRING) ? atoi(tp->value->cstring) : (int)tp->value->int32;
}

static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

// "HH:MM" from the settings page, as minutes after midnight
static int parse_clock(const char *s, int fallback) {
  const char *colon = strchr(s, ':');
  if (!colon) return fallback;
  int m = atoi(s) * 60 + atoi(colon + 1);
  return m >= 0 && m < 1440 ? m : fallback;
}

static void sanitise(void) {
  s_cfg.animate = clamp(s_cfg.animate, 0, 2);
  s_cfg.hours = clamp(s_cfg.hours, 1, 3);
  s_cfg.row = clamp(s_cfg.row, ROW_OFF, ROW_THREE);
  s_cfg.wind_unit = clamp(s_cfg.wind_unit, 0, 2);
  for (int i = 0; i < 3; i++) s_cfg.slot[i] = clamp(s_cfg.slot[i], ROW_RAIN, ROW_GUSTS);
  if (s_cfg.theme == THEME_PAPER) { s_cfg.theme = 0; s_cfg.mode = MODE_LIGHT; }
  s_cfg.theme = clamp(s_cfg.theme, 0, (int)ARRAY_LENGTH(THEMES) - 1);
  s_cfg.mode = clamp(s_cfg.mode, MODE_AUTO, MODE_TIMES);
  s_cfg.light_from %= 1440;
  s_cfg.dark_from %= 1440;
  s_cfg.accent = clamp(s_cfg.accent, -1, (int)ARRAY_LENGTH(ACCENTS) - 1);
  s_cfg.lines = s_cfg.lines ? 1 : 0;
  s_cfg.station_sky = s_cfg.station_sky ? 1 : 0;
  s_cfg.row_style = s_cfg.row_style ? 1 : 0;
  s_cfg.step_goal = s_cfg.step_goal ? clamp(s_cfg.step_goal, 1000, 60000) : 10000;
  s_cfg.beads = s_cfg.beads ? 1 : 0;
  s_cfg.date = s_cfg.date ? 1 : 0;
  s_cfg.shake = s_cfg.shake ? 1 : 0;
  if (s_cfg.layout != LAYOUT_CLASSIC && s_cfg.layout != LAYOUT_RAMP &&
      s_cfg.layout != LAYOUT_BOARD && s_cfg.layout != LAYOUT_STATION) s_cfg.layout = LAYOUT_SUN;
  s_cfg.clockfx = clamp(s_cfg.clockfx, FX_ASSEMBLE, FX_BOARD);
}

// The font has capitals without accents, so accented Latin letters lose theirs.
static void set_city(const char *name) {
  static const char PLAIN[] = "AAAAAAACEEEEIIIIDNOOOOO OUUUUY";   // U+00C0 to U+00DD
  size_t n = 0;
  for (const uint8_t *p = (const uint8_t *)name; *p && n + 1 < sizeof(s_city); p++) {
    char c = *p;
    if (*p == 0xC3 && p[1]) {
      int i = (*++p & 0x1F);
      c = i < (int)sizeof(PLAIN) - 1 ? PLAIN[i] : ' ';
    } else if (*p >= 0x80) {
      continue;
    } else if (c >= 'a' && c <= 'z') {
      c -= 32;
    }
    s_city[n++] = c;
  }
  s_city[n] = '\0';
}

static void inbox_received_handler(DictionaryIterator *iter, void *context) {
  Tuple *tp;
  bool settings = false;
  if ((tp = dict_find(iter, MESSAGE_KEY_ANIMATE))) { s_cfg.animate = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_SHAKE)))   { s_cfg.shake = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_HOURS)))   { s_cfg.hours   = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_ROW)))     { s_cfg.row     = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_THEME)))   { s_cfg.theme   = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_ACCENT)))  { s_cfg.accent  = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_SHOW_DATE))) { s_cfg.date = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_LINES)))     { s_cfg.lines = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_MODE)))      { s_cfg.mode = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_LIGHT_FROM)) && tp->type == TUPLE_CSTRING) {
    s_cfg.light_from = parse_clock(tp->value->cstring, s_cfg.light_from);
    settings = true;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_DARK_FROM)) && tp->type == TUPLE_CSTRING) {
    s_cfg.dark_from = parse_clock(tp->value->cstring, s_cfg.dark_from);
    settings = true;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_STATION_SKY))) { s_cfg.station_sky = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_ROW_STYLE))) { s_cfg.row_style = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_WIND_UNIT))) { s_cfg.wind_unit = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_SLOT1)))     { s_cfg.slot[0]   = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_SLOT2)))     { s_cfg.slot[1]   = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_SLOT3)))     { s_cfg.slot[2]   = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_STEP_GOAL))) {   // typed by hand, so keep it in range before it is stored
    int goal = tuple_int(tp);
    s_cfg.step_goal = goal > 0 ? clamp(goal, 1000, 60000) : 10000;
    settings = true;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_BEADS)))     { s_cfg.beads = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_LAYOUT)))    { s_cfg.layout = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_CLOCK_FX)))  { s_cfg.clockfx = tuple_int(tp); settings = true; }
  Tuple *gps = dict_find(iter, MESSAGE_KEY_USE_GPS);
  Tuple *city = dict_find(iter, MESSAGE_KEY_CITY);
  if (gps) {
    set_city(!tuple_int(gps) && city && city->type == TUPLE_CSTRING ? city->value->cstring : "");
    persist_write_string(PKEY_CITY, s_city);
    settings = true;
  } else if (city && city->type == TUPLE_CSTRING) {   // comes with the weather it names
    set_city(city->value->cstring);
    persist_write_string(PKEY_CITY, s_city);
  }
  if (settings) {
    sanitise();
    persist_write_data(PKEY_SETTINGS, &s_cfg, sizeof(s_cfg));
    update_sensors();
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
    const uint32_t KEYS[] = { MESSAGE_KEY_WX_RAIN, MESSAGE_KEY_WX_UV, MESSAGE_KEY_WX_WIND, MESSAGE_KEY_WX_GUSTS };
    uint8_t *const INTO[] = { s_extra.rain, s_extra.uv, s_extra.wind, s_extra.gusts };
    for (int i = 0; i < 4; i++) {
      Tuple *hours = dict_find(iter, KEYS[i]);
      if (hours && hours->length == HOURLY) memcpy(INTO[i], hours->value->data, HOURLY);
      else memset(INTO[i], 255, HOURLY);
    }
    Tuple *dir = dict_find(iter, MESSAGE_KEY_WX_WIND_DIR);
    if (dir && dir->length == HOURLY) memcpy(s_extra.wind_dir, dir->value->data, HOURLY);
    else memset(s_extra.wind_dir, 0, HOURLY);
    s_extra.base = s_wx.base;
    Tuple *unit = dict_find(iter, MESSAGE_KEY_WX_WIND_UNIT);
    if (unit) s_extra.wind_unit = unit->value->int32;
    if ((tp = dict_find(iter, MESSAGE_KEY_WX_AQI))) {
      s_extra.aqi = tp->value->int32;
      s_extra.aqi_at = time(NULL);
    }
    persist_write_data(PKEY_EXTRA, &s_extra, sizeof(s_extra));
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
  if (persist_exists(PKEY_SETTINGS)) {
    persist_read_data(PKEY_SETTINGS, &s_cfg, sizeof(s_cfg));
  } else {
    // An update from a version whose settings were never saved keeps the face it had: a stored
    // forecast tells it from a new install. Stored at once, so it is decided only one time.
    if (persist_exists(PKEY_WEATHER)) { s_cfg.layout = LAYOUT_SUN; s_cfg.clockfx = FX_ASSEMBLE; }
    persist_write_data(PKEY_SETTINGS, &s_cfg, sizeof(s_cfg));
  }
  if (persist_get_size(PKEY_WEATHER) == (int)sizeof(s_wx)) persist_read_data(PKEY_WEATHER, &s_wx, sizeof(s_wx));
  if (persist_get_size(PKEY_EXTRA) == (int)sizeof(s_extra)) persist_read_data(PKEY_EXTRA, &s_extra, sizeof(s_extra));
  if (persist_exists(PKEY_CITY)) persist_read_string(PKEY_CITY, s_city, sizeof(s_city));
  sanitise();
  set_time();
  read_sleep();

  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers){ .load = window_load, .unload = window_unload });
  window_stack_push(s_window, true);

  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
  battery_state_service_subscribe(battery_handler);
  connection_service_subscribe((ConnectionHandlers){ .pebble_app_connection_handler = connection_handler });
  unobstructed_area_service_subscribe((UnobstructedAreaHandlers){ .change = peek_change, .did_change = peek_done }, NULL);
  app_focus_service_subscribe_handlers((AppFocusHandlers){ .will_focus = will_focus, .did_focus = did_focus });
  update_sensors();
  app_message_register_inbox_received(inbox_received_handler);
  app_message_register_outbox_failed(outbox_failed_handler);
  app_message_open(1024, 64);
  app_timer_register(3000, first_request, NULL);   // once the phone's JS has had time to start
  animate(true);
}

static void deinit(void) {
  if (s_timer) app_timer_cancel(s_timer);
  tick_timer_service_unsubscribe();
  battery_state_service_unsubscribe();
  connection_service_unsubscribe();
  unobstructed_area_service_unsubscribe();
  app_focus_service_unsubscribe();
  if (s_listening) accel_data_service_unsubscribe();
  window_destroy(s_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
