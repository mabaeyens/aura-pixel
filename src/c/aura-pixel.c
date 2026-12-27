// Aura Pixel: a pixel-type weather watchface for Pebble Time 2.
// Everything on screen is drawn from the small bitmaps in font.h and a few
// procedural shapes, so the face ships no image resources besides its menu icon.

#include <pebble.h>
#include "message_keys.auto.h"
#include "font.h"

// ---- Settings ----------------------------------------------------------------

// 2 and 4 were the Sky and Stack layouts; saved settings may still hold them.
enum { TEXT_STANDARD = 0, TEXT_TALL = 2, TEXT_BIG = 3 };
enum { LAYOUT_CLASSIC = 0, LAYOUT_SUN = 1, LAYOUT_RAMP = 3 };
enum { ROW_OFF, ROW_SUN, ROW_STEPS, ROW_BATTERY, ROW_HEART };
enum { FX_ASSEMBLE, FX_DROP, FX_ROLL, FX_WIPE, FX_MIX, FX_BOARD };

typedef struct {
  uint8_t animate;   // 0 still, 1 animated, 2 battery saver
  uint8_t hours;     // forecast rows, 1..3
  uint8_t row;       // ROW_*
  uint8_t theme;     // index into THEMES
  int8_t accent;     // index into ACCENTS, -1 = the scheme's own
  uint8_t week;      // 1 shows the week number
  uint8_t date;      // 1 shows the date row
  uint8_t layout;    // LAYOUT_*
  uint8_t text_size; // date and bottom rows: TEXT_STANDARD, TEXT_TALL or TEXT_BIG
  uint8_t clockfx;   // FX_*
  uint8_t beads;     // 1 makes the 5 px dots 6 px wide, so they touch sideways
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

static Settings s_cfg = { .animate = 1, .hours = 3, .row = ROW_SUN, .theme = 0, .accent = -1, .week = 1, .date = 1, .layout = LAYOUT_SUN, .clockfx = FX_ASSEMBLE };
static Weather s_wx;

// ---- Colour schemes ----------------------------------------------------------

typedef struct {
  uint32_t bg, fg, dim, rule, accent, panel, sun, cloud, water, moon;
  uint32_t temp;      // 0 = Aura temperature ramp, else one fixed colour
  bool festive;       // snow and a tree in the weather panel
} Theme;

enum { THEME_MONO = 5, THEME_PAPER = 6 };

static const Theme THEMES[] = {
  // bg       fg        dim       rule      accent    panel     sun       cloud     water     moon      temp
  { 0x000000, 0xFFFFFF, 0xAAAAAA, 0x555555, 0xFF5555, 0x000055, 0xFFFF00, 0xFFFFFF, 0x55AAFF, 0xFFFFAA, 0, false },        // Aura
  { 0x005500, 0xFFFFFF, 0xAAFFAA, 0x00AA55, 0xFF0000, 0x550000, 0xFFFF55, 0xFFFFFF, 0xAAFFFF, 0xFFFFAA, 0xFFFF55, true }, // Christmas
  { 0x000055, 0xFFFFFF, 0xAAFFFF, 0x0055AA, 0x00FFFF, 0x0055AA, 0xFFFF55, 0xAAFFFF, 0x00FFFF, 0xFFFFFF, 0xAAFFFF, false },// Ocean
  { 0x550055, 0xFFFFAA, 0xFFAAAA, 0xAA0055, 0xFF5500, 0xAA0055, 0xFFFF00, 0xFFAAAA, 0xFFAA00, 0xFFFFAA, 0xFFAA00, false },// Sunset
  { 0x000000, 0x00FFFF, 0xFF55FF, 0x5500AA, 0xFF00AA, 0x000000, 0xFFFF00, 0x00FFFF, 0xFF00FF, 0xFFFFAA, 0xAAFF00, false },// Neon
  { 0x000000, 0xFFFFFF, 0xAAAAAA, 0x555555, 0xFFFFFF, 0x000000, 0xFFFFFF, 0xAAAAAA, 0xAAAAAA, 0xFFFFFF, 0xFFFFFF, false },// Mono
  { 0xFFFFFF, 0x000000, 0x555555, 0xAAAAAA, 0xFF5500, 0x0000AA, 0xFFFF00, 0xFFFFFF, 0x55AAFF, 0x5555AA, 0x000000, false },// Paper
};

static const uint32_t ACCENTS[] = {
  0xFF5555, 0xFF5500, 0xFFAA00, 0xAAFF00, 0x00AA55,
  0x00FFFF, 0x55AAFF, 0xAA55FF, 0xFF00AA, 0xFFAAFF,
};

static const Theme *theme(void) { return &THEMES[s_cfg.theme]; }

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
  return s_cfg.theme == 6 ? PAPER[i] : C[i];
}

static int celsius(int t) { return s_wx.fahrenheit ? (t - 32) * 5 / 9 : t; }

static uint32_t temp_color(int t) {
  if (theme()->temp) return theme()->temp;
  uint32_t c = ramp_color(celsius(t));
  if (s_cfg.theme != 0) return c;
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
static bool s_saver;              // this burst moves only the clock digits that changed
// The burst frame for everything but the clock digits.
static int scene_frame(void) { return s_saver ? -1 : s_frame; }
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
  if (scene_frame() < 0) return 0;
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

// An airport board: every dot of a changing digit blinks at random until its turn
// comes to settle on the new time, left digits a little before right ones.
static void draw_board_digit(GContext *ctx, int d, int x, int y, int px, int py, int build, int seed, uint32_t colour) {
  for (int row = 0; row < 11; row++) {
    for (int col = 0; col < 7; col++) {
      int cell = seed * 100 + row * 7 + col;
      bool on = build < 5 + 2 * seed + hash(cell, 1) % 8 ? hash(cell, build + 2) % 2
                                                       : (BIG_DIGITS[d][row] & (64 >> col)) != 0;
      if (on) round_dot(ctx, x + col * px, y + row * py, px - 1, py - 1, colour);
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
      round_dot(ctx, dot, y + at * py, px - 1, py - 1, colour);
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
      round_dot(ctx, x + col * px + dx, y + row * py + dy, px - 1, py - 1, colour);
    }
  }
}

// The bar that uncovers the new time in the Wipe effect.
static void draw_wipe_bar(GContext *ctx, int x, int w, int y, int h, uint32_t colour) {
  if (clock_fx() != FX_WIPE || s_saver || s_frame < 0 || s_frame >= CLOCK_FRAMES) return;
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
  compose_art(g, cat, code & NIGHT_BIT, scene_frame() < 0 ? 0 : scene_frame());
  uint32_t ink[] = { 0, th->sun, th->fg == 0 ? 0xFFFFAA : th->moon, th->cloud, th->water,
                     th->water, 0xFFFFFF, 0x00AA00, 0xFF0000, 0xFFFF00, 0xAA5500 };
  // In Paper the art is on deep blue or light blue, so rain and the far cloud are paler.
  if (s_cfg.theme == THEME_PAPER) ink[INK_BACK] = ink[INK_WATER] = 0xAAFFFF;
  for (int y = 0; y < ART_N; y++) {
    for (int x = 0; x < ART_N; x++) {
      if (g[y][x]) round_dot(ctx, x0 + x * pitch, y0 + y * pitch, s_cfg.beads ? pitch : pitch - 1, pitch - 1, ink[g[y][x]]);
    }
  }
}

static void draw_art(GContext *ctx, GRect box, int code) {
  graphics_context_set_fill_color(ctx, GColorFromHEX(theme()->panel));
  graphics_fill_rect(ctx, box, 6, GCornersAll);
  int pitch = (box.size.w < box.size.h ? box.size.w : box.size.h) / ART_N;
  draw_weather_dots(ctx, box.origin.x + (box.size.w - ART_N * pitch + 1) / 2,
                    box.origin.y + (box.size.h - ART_N * pitch + 1) / 2, pitch, code);
}

// A 12 x 9 pixel icon drawn with dots of k pixels.
static void draw_icon(GContext *ctx, int x, int y, int code, int k) {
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
  if (s_cfg.theme == THEME_PAPER) {   // the icons sit on white, unlike the art
    sky = (night && cat != WX_STORM) ? 0x5500AA : 0xFF5500;
    cloud = 0x555555;
    water = 0x0055AA;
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

static void draw_weather(GContext *ctx, int w, int top, int height) {
  int now = 0, code = 0;
  bool have = current_weather(&now, &code);
  if (have) {
    draw_art(ctx, GRect(4, top, 78, height), code);
  } else {
    graphics_context_set_fill_color(ctx, GColorFromHEX(theme()->panel));
    graphics_fill_rect(ctx, GRect(4, top, 78, height), 6, GCornersAll);
    text(ctx, 4 + (78 - text_width("--", 3)) / 2, top + (height - 21) / 2, "--", 3, theme()->dim);
  }
  char buf[8];
  if (have) snprintf(buf, sizeof(buf), "%d", now); else snprintf(buf, sizeof(buf), "--");
  int k = text_width(buf, 4) > 70 ? 3 : 4;
  text(ctx, 88, top + 16, "NOW", 2, theme()->dim);
  text_right(ctx, w - 3, top + 30 - 7 * k, buf, k, have ? temp_color(now) : theme()->dim);
  int n = s_cfg.hours == 1 ? 1 : 2;
  for (int i = 1; i <= n; i++) {
    int t = 0, c = 0;
    bool ok = hour_at(i, &t, &c);
    int y = n == 1 ? top + height - 34 : i == 2 ? top + height - 23 : top + 30 + (height - 74) / 2;
    int move = slide(w - 82, 2 * i);
    snprintf(buf, sizeof(buf), "%dH", i);
    text(ctx, 89 + move, y + 7, buf, 2, theme()->dim);
    if (ok) { draw_icon(ctx, 116 + move, y + 3, c, 2); snprintf(buf, sizeof(buf), "%d", t); }
    else snprintf(buf, sizeof(buf), "--");
    text_right(ctx, w - 3 + move, y, buf, 3, ok ? temp_color(t) : theme()->dim);
  }
}

static bool current_weather(int *temp, int *code);
static uint32_t weather_accent(bool have, int temp);
static bool next_sun(int32_t *when, bool *rising);
static int scroll_offset(int w);

// ---- Time left to the next sunrise or sunset ---------------------------------

static void left_text(char *out, size_t size) {
  int32_t when; bool rising;
  out[0] = '\0';
  if (!next_sun(&when, &rising)) return;
  int s = when - time(NULL), h = s / 3600 % 100, m = s % 3600 / 60;
  if (h) snprintf(out, size, "%dH%02d", h, m); else snprintf(out, size, "%dM", m);
}
// Time left, between the label and the time; hours only if that is all that fits.
static void draw_left(GContext *ctx, int w, int y, const char *label, const char *value) {
  if (s_cfg.row != ROW_SUN) return;
  char rest[12];
  left_text(rest, sizeof(rest));
  int from = 6 + text_width(label, 2), to = w - 4 - text_width(value, 2);
  char *h = strchr(rest, 'H');
  if (h && text_width(rest, 2) > to - from - 8) h[1] = '\0';
  text(ctx, (from + to - text_width(rest, 2)) / 2 + scroll_offset(w), y, rest, 2, theme()->dim);
}

// ---- Date row and bottom row -------------------------------------------------

// How far a scrolling row still is from its resting place.
static int scroll_offset(int w) { return slide(w, 0); }

static void upcase(char *s) {
  for (; *s; s++) if (*s >= 'a' && *s <= 'z') *s -= 32;
}

static int text_kx(void) { return s_cfg.text_size == TEXT_BIG ? 3 : 2; }
static int text_ky(void) { return s_cfg.text_size ? 3 : 2; }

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
  int kx = text_kx(), ky = text_ky();
  int x = s_cfg.text_size ? 4 : 6, y = s_cfg.text_size ? 4 : 6;
  text_xy(ctx, x - off, y, date, kx, ky, theme()->fg);
  bool sky = s_cfg.layout == LAYOUT_SUN;
  // the biggest date takes the whole width
  if (s_cfg.week && s_cfg.text_size != TEXT_BIG) {
    text_xy(ctx, w - 4 - off - text_width(week, kx), y, week, kx, ky, sky ? theme()->fg : accent());
  }
}

static void format_clock(time_t when, char *out, size_t size) {
  struct tm *t = localtime(&when);
  int h = t->tm_hour;
  if (!clock_is_24h_style()) { h %= 12; if (h == 0) h = 12; }
  snprintf(out, size, "%d:%02d", h, t->tm_min);
}

static bool row_content(char *label, size_t label_size, char *value, size_t value_size) {
  snprintf(label, label_size, "%s", "");
  snprintf(value, value_size, "--");
  switch (s_cfg.row) {
    case ROW_SUN: {
      time_t now = time(NULL);
      snprintf(label, label_size, "SUNSET");
      for (int i = 0; s_wx.fetched && i < 4; i++) {
        if (s_wx.sun[i] > now) {
          snprintf(label, label_size, (i & 1) ? "SUNSET" : "SUNRISE");
          format_clock(s_wx.sun[i], value, value_size);
          break;
        }
      }
      break;
    }
    case ROW_STEPS:
      snprintf(label, label_size, "STEPS");
#if defined(PBL_HEALTH)
      snprintf(value, value_size, "%d", (int)health_service_sum_today(HealthMetricStepCount));
#endif
      break;
    case ROW_HEART: {
      snprintf(label, label_size, "HEART");
#if defined(PBL_HEALTH)
      int hr = (int)health_service_peek_current_value(HealthMetricHeartRateBPM);
      if (hr > 0) snprintf(value, value_size, "%d", hr);
#endif
      break;
    }
    case ROW_BATTERY:
      snprintf(label, label_size, "BATTERY");
      snprintf(value, value_size, "%d%%", battery_state_service_peek().charge_percent);
      break;
    default:
      return false;
  }
  return true;
}

static void draw_row(GContext *ctx, int w, int y) {
  char label[10], value[12];
  if (!row_content(label, sizeof(label), value, sizeof(value))) return;
  int off = scroll_offset(w);
  int ft = 0, fc = 0;
  bool fh = current_weather(&ft, &fc);
  uint32_t mark = weather_accent(fh, ft);

  if (!s_cfg.text_size) {
    text(ctx, 6 + off, y, label, 2, mark);
    text_right(ctx, w - 4 + off, y, value, 2, theme()->fg);
    draw_left(ctx, w, y, label, value);
    return;
  }
  // the taller sizes have no room for the time left
  int kx = text_kx();
  if (s_cfg.text_size == TEXT_BIG && s_cfg.row == ROW_SUN) {
    // an arrow stands for the word: down for sunset, up for sunrise
    bool up = label[3] == 'R';
    for (int i = 0; i < 4; i++) {
      int half = up ? i : 3 - i;
      fill(ctx, 15 - half * 3 + off, y + (up ? 0 : 9) + i * 3, half * 6 + 3, 3, mark);
    }
    fill(ctx, 15 + off, y + (up ? 12 : 0), 3, 9, mark);
    text_xy(ctx, 34 + off, y, value, 3, 3, theme()->fg);
    return;
  }
  text_xy(ctx, 4 + off, y, label, 2, 3, mark);
  text_xy(ctx, w - 4 + off - text_width(value, kx), y, value, kx, 3, theme()->fg);
}

// ---- Sun path ----------------------------------------------------------------

static bool current_weather(int *temp, int *code) {
  if (s_wx.fetched && time(NULL) - s_wx.fetched < 3600) {
    *temp = s_wx.temp;
    *code = s_wx.code;
    return true;
  }
  return hour_at(0, temp, code);
}

#define SKY_H      88    // the sky, above the colour rule
#define ARC_RX     76
#define TWILIGHT   2400  // seconds either side of sunrise and sunset

// The stretch of day or night we are in, from the sun times the phone sent.
typedef struct {
  int32_t from, to;
  bool night, known;
} Span;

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

// The Aura scheme paints the sky by the sun; the others have their own colour.
static void draw_sky_colour(GContext *ctx, int w, Span span, int32_t now) {
  if (s_cfg.theme != 0) {
    fill(ctx, 0, 0, w, SKY_H, s_cfg.theme == THEME_PAPER ? 0x55AAFF : theme()->panel);
    return;
  }
  static const uint32_t DAY[3]   = { 0x0000AA, 0x0055AA, 0x0055FF };
  static const uint32_t DUSK[3]  = { 0x550055, 0xAA0055, 0xFF5500 };
  static const uint32_t NIGHT[3] = { 0x000000, 0x000055, 0x0000AA };
  const uint32_t *c = DAY;
  if (span.known) {
    if (now - span.from < TWILIGHT || span.to - now < TWILIGHT) c = DUSK;
    else if (span.night) c = NIGHT;
  }
  // 2 px ordered dither, top colour to bottom colour.
  static const uint8_t BAYER[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
  uint8_t argb[3] = { GColorFromHEX(c[0]).argb, GColorFromHEX(c[1]).argb, GColorFromHEX(c[2]).argb };
  GBitmap *fb = graphics_capture_frame_buffer(ctx);
  if (!fb) {
    fill(ctx, 0, 0, w, SKY_H, c[1]);
    return;
  }
  for (int y = 0; y < SKY_H; y++) {
    GBitmapDataRowInfo row = gbitmap_get_data_row_info(fb, y);
    for (int x = row.min_x; x <= row.max_x && x < w; x++) {
      int v = (y & ~1) * 32 / SKY_H + BAYER[(y / 2) & 3][(x / 2) & 3];   // 0 .. 47
      row.data[x] = argb[v / 16];
    }
  }
  graphics_release_frame_buffer(ctx, fb);
  // flat bands behind the small text, in the darkest colour of this sky
  if (s_cfg.date) fill(ctx, 0, 0, w, s_cfg.text_size ? 27 : 22, c[0]);
  int below = s_cfg.row == ROW_OFF ? 0 : s_cfg.text_size ? 23 : 19;
  fill(ctx, 0, SKY_H - below, w, below, c[0]);
}

// Stars, rain, snow and fog across the whole sky. `t` is the animation step.
static bool inside(GRect r, int x, int y) {
  return x >= r.origin.x && x < r.origin.x + r.size.w && y >= r.origin.y && y < r.origin.y + r.size.h;
}

// `keep` is the rectangle of the temperature, which nothing may fall across.
static void draw_sky_weather(GContext *ctx, int w, int code, bool night, int t, GRect keep) {
  const Theme *th = theme();
  int cat = wx_category(code & ~NIGHT_BIT);
  bool snow = cat == WX_SNOW || th->festive;
  if (night && (cat == WX_CLEAR || cat == WX_PARTLY)) {
    for (int i = 0; i < 14; i++) {
      if (t && (i + t / 3) % 4 == 0) continue;   // twinkle
      int x = 4 + hash(i, 3) % (w - 8);
      int more = s_cfg.row == ROW_OFF ? 16 : 0;   // the arc reaches lower without the sun times
      int y = s_cfg.date ? 22 + hash(i, 5) % (36 + more) : 4 + hash(i, 5) % (54 + more);   // clear of the date
      if (!inside(keep, x, y)) round_dot(ctx, x, y, 4, 4, 0xFFFFFF);
    }
  }
  if (cat == WX_RAIN || cat == WX_SHOWERS || cat == WX_STORM || snow) {
    int n = (cat == WX_SHOWERS) ? 12 : 22;
    for (int i = 0; i < n; i++) {
      int x = 3 + hash(i, 7) % (w - 8);
      int y = (hash(i, 9) + t * (snow ? 2 : 6)) % (SKY_H - 6);
      if ((s_cfg.date && y < (s_cfg.text_size ? 28 : 24)) || y > SKY_H - (s_cfg.row == ROW_OFF ? 8 : 20) || inside(keep, x, y)) continue;
      if (snow) {
        round_dot(ctx, x, y, 4, 4, 0xFFFFFF);
      } else {
        uint32_t rain = s_cfg.theme == THEME_PAPER ? 0x0000AA : th->water;
        fill(ctx, x + 2, y, 3, 3, rain);
        fill(ctx, x, y + 4, 3, 3, rain);
      }
    }
  }
  if (cat == WX_FOG) {
    for (int y = 30; y < 68; y += 9) {
      int shift = ((y / 9) & 1) ? t % 8 : -(t % 8);
      for (int x = -8; x < w + 8; x += 6) {
        if (!inside(keep, x + shift, y)) round_dot(ctx, x + shift, y, 5, 5, th->dim);
      }
    }
  }
}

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
  for (int j = -12; j <= 12; j++) {
    for (int i = -12; i <= 12; i++) {
      int r2 = i * i + j * j;
      // with the date row on, a smaller sun stays clear of the date and the temperature
      bool small = s_cfg.date;
      if (night) {
        if (r2 <= 56 && (i - 4) * (i - 4) + (j + 3) * (j + 3) > 42) fill(ctx, cx + i, cy + j, 1, 1, th->moon);
      } else {
        bool disc = r2 <= (small ? 20 : 36);
        bool ray = r2 >= (small ? 36 + pulse * 13 : 64 + pulse * 17) && r2 <= (small ? 50 + pulse * 15 : 110 + pulse * 26) && (i == 0 || j == 0 || abs(i) == abs(j));
        if (disc || ray) fill(ctx, cx + i, cy + j, 1, 1, th->sun);
      }
    }
  }
}

static void draw_sun_path(GContext *ctx, int w) {
  int32_t now = time(NULL);
  Span span = sun_span(now);
  int temp = 0, code = 0;
  bool have = current_weather(&temp, &code);
  int t = scene_frame() < 0 ? 0 : scene_frame();
  const Theme *th = theme();

  // Without the date row the arc, the icon and the temperature all grow.
  bool date = s_cfg.date;
  bool tall = date && s_cfg.text_size;
  // With the bottom row off the sun times go too, and the arc takes their room.
  bool times = s_cfg.row != ROW_OFF;
  int base = !times ? 78 : tall ? 63 : 62, ry = !times ? (tall ? 46 : date ? 50 : 66) : tall ? 31 : date ? 34 : 52;
  int k = date ? 4 : 5, icon_k = date ? 2 : 3;

  char buf[8];
  if (have) snprintf(buf, sizeof(buf), "%d", temp);
  else snprintf(buf, sizeof(buf), "--");
  bool icon = have && wx_category(code & ~NIGHT_BIT) != WX_CLEAR;   // the arc already shows a clear sky
  int icon_w = icon ? ICON_W * icon_k + 6 : 0;
  if (icon_w + text_width(buf, k) > 112) {
    k--;
    icon_k = 2;
    icon_w = icon ? ICON_W * icon_k + 6 : 0;
  }
  int x = (w - icon_w - text_width(buf, k)) / 2;
  int y = base - 7 * k + 4;

  draw_sky_colour(ctx, w, span, now);
  if (have) draw_sky_weather(ctx, w, code, span.night, t, GRect(x - 4, y - 4, icon_w + text_width(buf, k) + 8, 7 * k + 8));

  int share = 0;
  if (span.known && span.to > span.from) share = (int)((int64_t)(now - span.from) * 100 / (span.to - span.from));
  for (int i = 0; i <= 100; i += 3) {
    int ax, ay;
    arc_point(i, base, ry, &ax, &ay);
    fill(ctx, ax - 1, ay - 1, 3, 3, (span.known && i <= share) ? (span.night ? th->moon : th->sun) : th->dim);
  }

  if (icon) draw_icon(ctx, x, y + (7 * k - ICON_H * icon_k) / 2, code, icon_k);
  text(ctx, x + icon_w, y, buf, k, th->fg);
  if (th->festive && x >= 48 && (!span.known || share > 30)) draw_tree(ctx, 34, base, t);

  if (span.known) {
    int bx, by;
    arc_point(share, base, ry, &bx, &by);
    draw_body(ctx, bx, by, span.night, t);
  }

  char from[8] = "--", to[8] = "--";
  if (span.known) {
    format_clock(span.from, from, sizeof(from));
    format_clock(span.to, to, sizeof(to));
  }
  int kx = text_kx(), ky = text_ky(), ty = SKY_H - (s_cfg.text_size ? 21 : 16);
  if (times) {
    text_xy(ctx, 4, ty, from, kx, ky, th->fg);
    text_xy(ctx, w - 4 - text_width(to, kx), ty, to, kx, ky, th->fg);
  }
  char rest[12] = "";
  if (times && span.known && !s_cfg.text_size) left_text(rest, sizeof(rest));
  text(ctx, (w - text_width(rest, 2)) / 2, SKY_H - 16, rest, 2, th->dim);   // apart from the two sun times

  // The rule under the sky takes the temperature's colour.
  uint32_t rule = s_cfg.accent >= 0 ? accent() : have ? temp_color(temp) : th->rule;
  fill(ctx, 0, SKY_H, w, 4, rule);
}

// ---- Columns -----------------------------------------------------------------

static void column_value(GContext *ctx, int x, int width, int dy, const char *s, int k, uint32_t colour) {
  text(ctx, x + (width - text_width(s, k)) / 2, (k == 3 ? 204 : 207) + dy, s, k, colour);
}

// The value of the steps, heart or battery column.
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
#endif
    case ROW_BATTERY:
      snprintf(out, size, "%d%%", battery_state_service_peek().charge_percent);
      break;
  }
}

static void draw_columns(GContext *ctx, int w) {
  const Theme *th = theme();
  bool extra = s_cfg.row >= ROW_STEPS;
  int hours = s_cfg.hours;
  if (extra && hours > 2) hours = 2;   // steps, battery or heart take a column
  int n = hours + (extra ? 1 : 0);
  int cw = (w - 8 - 3 * (n - 1)) / n;
  char buf[12];

  if (n == 1) {
    // A single hour takes the whole width: label, large icon, large temperature.
    int temp = 0, code = 0;
    bool ok = hour_at(1, &temp, &code);
    int dy = slide(60, 0);
    fill(ctx, 4, 171 + dy, cw, 4, ok ? temp_color(temp) : th->rule);
    if (ok) snprintf(buf, sizeof(buf), "%d", temp);
    else snprintf(buf, sizeof(buf), "--");
    int lead = text_width("1H", 2) + 10 + (ok ? ICON_W * 3 + 12 : 0);
    int k = lead + text_width(buf, 5) > cw ? 4 : 5;
    int x = 4 + (cw - lead - text_width(buf, k)) / 2;
    text(ctx, x, 194 + dy, "1H", 2, th->dim);
    if (ok) draw_icon(ctx, x + text_width("1H", 2) + 10, 188 + dy, code, 3);
    text(ctx, x + lead, 202 - 7 * k / 2 + dy, buf, k, ok ? temp_color(temp) : th->dim);
    return;
  }

  // 3 if every value fits its column at that size.
  int k = 3;
  for (int i = 0; i < hours; i++) {
    int temp = 0, code = 0;
    if (hour_at(i + 1, &temp, &code)) snprintf(buf, sizeof(buf), "%d", temp);
    else snprintf(buf, sizeof(buf), "--");
    if (text_width(buf, 3) > cw) k = 2;
  }

  for (int i = 0; i < hours; i++) {
    int x = 4 + i * (cw + 3);
    int dy = slide(60, 2 * i);
    int temp = 0, code = 0;
    bool ok = hour_at(i + 1, &temp, &code);
    fill(ctx, x, 171 + dy, cw, 4, ok ? temp_color(temp) : th->rule);
    snprintf(buf, sizeof(buf), "%dH", i + 1);
    int head = text_width(buf, 2) + 6 + ICON_W * 2;
    int hx = x + (cw - head) / 2;
    text(ctx, hx, 182 + dy, buf, 2, th->dim);
    if (ok) {
      draw_icon(ctx, hx + text_width(buf, 2) + 6, 180 + dy, code, 2);
      snprintf(buf, sizeof(buf), "%d", temp);
    } else {
      snprintf(buf, sizeof(buf), "--");
    }
    column_value(ctx, x, cw, dy, buf, k, ok ? temp_color(temp) : th->dim);
  }

  if (!extra) return;
  int x = 4 + hours * (cw + 3);
  int dy = slide(60, 2 * hours);
  const char *label = s_cfg.row == ROW_STEPS ? "STEPS" : s_cfg.row == ROW_HEART ? "HEART" : "BATT";
  extra_value(buf, sizeof(buf));
  fill(ctx, x, 171 + dy, cw, 4, accent());
  text(ctx, x + (cw - text_width(label, 2)) / 2, 182 + dy, label, 2, th->dim);
  column_value(ctx, x, cw, dy, buf, text_width(buf, k) > cw ? 2 : k, th->fg);
}

static void draw_sun_layout(GContext *ctx, int w, struct tm *t) {
  draw_sun_path(ctx, w);
  if (s_cfg.date) draw_date(ctx, w, t);
  draw_columns(ctx, w);
  draw_clock(ctx, w, 99, 6, 6);   // last, so flying pixels pass over the rest
}

// ---- Shared by Sun path and Ramp -----------------------------------------------

// The layouts take their accent from the current temperature, unless one is
// picked in settings.
static uint32_t weather_accent(bool have, int temp) {
  if (s_cfg.accent >= 0) return accent();
  return have ? temp_color(temp) : theme()->dim;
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

// ---- Ramp --------------------------------------------------------------------

// The clock first, then now and the next hours as bars whose height and colour
// follow the temperature.
static void draw_ramp_layout(GContext *ctx, int w, struct tm *t) {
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
  if (s_cfg.date) draw_date(ctx, w, t);

  // Without the bottom row the bars reach further down and stand taller.
  bool row = s_cfg.row != ROW_OFF;
  bool raised = row && s_cfg.text_size;
  int base = raised ? 183 : row ? 189 : 208, least = raised ? 14 : s_cfg.date ? (row ? 16 : 24) : (row ? 22 : 28), range = raised ? 20 : s_cfg.date ? (row ? 22 : 38) : (row ? 30 : 42);
  int cw = (w - 4) / n;
  char buf[12];
  for (int i = 0; i < n; i++) {
    int x = 2 + i * cw, mid = x + cw / 2;
    int height = ok[i] ? least + (temps[i] - lo) * range / span : least;
    height -= slide(height, 2 * i);
    int top = base - height;
    if (ok[i]) {
      draw_icon(ctx, mid - ICON_W, top - 40, codes[i], 2);
      snprintf(buf, sizeof(buf), "%d", temps[i]);
    } else {
      snprintf(buf, sizeof(buf), "--");
    }
    text(ctx, mid - text_width(buf, 2) / 2, top - 18, buf, 2, ok[i] ? temp_color(temps[i]) : th->dim);
    // The top dots are the temperature itself; up to three rows below are 2 degrees colder each.
    // Beads are the clock's 6 x 6 dot, so each row needs one more pixel.
    int step = s_cfg.beads ? 7 : 6;
    int cells = n == 2 ? 8 : (cw - 4) / 6, bx = mid - cells * 3, rows = (height + 1) / step;
    for (int y = base - step, r = 0; y >= top - 1; y -= step, r++) {
      uint32_t dot = !ok[i] ? th->rule : s_cfg.theme == THEME_MONO ? th->temp : ramp_color(celsius(temps[i]) - (rows - 1 - r < 3 ? 2 * (rows - 1 - r) : 6));
      if (ok[i] && r == rows - 1) dot = temp_color(temps[i]);   // the same colour as the number
      for (int col = 0; col < cells; col++) round_dot(ctx, bx + col * 6, y, 5, step - 1, dot);
    }
    if (i) snprintf(buf, sizeof(buf), "%dH", i);
    else snprintf(buf, sizeof(buf), "NOW");
    text(ctx, mid - text_width(buf, 2) / 2, base + 3, buf, 2, th->dim);
  }

  if (row) draw_row(ctx, w, s_cfg.text_size ? 205 : 212);
  draw_clock(ctx, w, s_cfg.date ? 28 : 5, 6, s_cfg.date ? 7 : 8);
}

// ---- Face --------------------------------------------------------------------

static void face_update_proc(Layer *layer, GContext *ctx) {
  GRect b = layer_get_bounds(layer);
  int w = b.size.w, h = b.size.h;
  time_t now = time(NULL);
  struct tm t = *localtime(&now);

  fill(ctx, 0, 0, w, h, theme()->bg);
  switch (s_cfg.layout) {
    case LAYOUT_SUN:   draw_sun_layout(ctx, w, &t); return;
    case LAYOUT_RAMP:  draw_ramp_layout(ctx, w, &t); return;
  }

  // Without a bottom row the clock and the weather block both grow.
  bool row = s_cfg.row != ROW_OFF;
  bool date = s_cfg.date;
  int py = (row ? 7 : 8) + (date ? 0 : 1);   // no date row: a taller clock
  int clock_y = date ? 31 : 4;
  int clock_h = 11 * py - 1;
  int weather_y = clock_y + clock_h + 7;
  int weather_h = (row ? h - (s_cfg.text_size ? 32 : 27) : h - 4) - weather_y;

  draw_weather(ctx, w, weather_y, weather_h);
  if (row) {
    draw_row(ctx, w, h - (s_cfg.text_size ? 25 : 18));
  }
  if (date) draw_date(ctx, w, &t);
  draw_clock(ctx, w, clock_y, 6, py);   // last, so flying pixels pass over the rest
}

// ---- Animation ---------------------------------------------------------------

static void frame_tick(void *data) {
  s_timer = NULL;
  // A battery saver burst ends as soon as the digits have landed.
  int end = !s_saver ? FRAMES : clock_fx() == FX_BOARD ? BOARD_FRAMES : CLOCK_FRAMES;
  if (++s_frame >= end) {
    s_frame = -1;
    s_build_all = false;
    s_saver = false;
  } else {
    s_timer = app_timer_register(FRAME_MS, frame_tick, NULL);
  }
  layer_mark_dirty(s_layer);
}

static void animate(bool build_all) {
  if (!s_cfg.animate) { layer_mark_dirty(s_layer); return; }
  if (s_timer) app_timer_cancel(s_timer);
  s_build_all = build_all;
  s_saver = s_cfg.animate == 2 && !build_all;   // a shake or a new setting plays it all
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
  s_cfg.animate = clamp(s_cfg.animate, 0, 2);
  s_cfg.hours = clamp(s_cfg.hours, 1, 3);
  s_cfg.row = clamp(s_cfg.row, ROW_OFF, ROW_HEART);
  s_cfg.theme = clamp(s_cfg.theme, 0, (int)ARRAY_LENGTH(THEMES) - 1);
  s_cfg.accent = clamp(s_cfg.accent, -1, (int)ARRAY_LENGTH(ACCENTS) - 1);
  if (s_cfg.text_size != TEXT_TALL && s_cfg.text_size != TEXT_BIG) s_cfg.text_size = TEXT_STANDARD;
  s_cfg.week = s_cfg.week ? 1 : 0;
  s_cfg.beads = s_cfg.beads ? 1 : 0;
  s_cfg.date = s_cfg.date ? 1 : 0;
  if (s_cfg.layout != LAYOUT_CLASSIC && s_cfg.layout != LAYOUT_RAMP) s_cfg.layout = LAYOUT_SUN;
  s_cfg.clockfx = clamp(s_cfg.clockfx, FX_ASSEMBLE, FX_BOARD);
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
  if ((tp = dict_find(iter, MESSAGE_KEY_SHOW_DATE))) { s_cfg.date = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_TEXT_SIZE))) { s_cfg.text_size = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_BEADS)))     { s_cfg.beads = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_LAYOUT)))    { s_cfg.layout = tuple_int(tp); settings = true; }
  if ((tp = dict_find(iter, MESSAGE_KEY_CLOCK_FX)))  { s_cfg.clockfx = tuple_int(tp); settings = true; }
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
