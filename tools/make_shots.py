"""The five store screenshots (PNG) and their animations (GIF), drawn by the settings preview.

The preview in src/pkjs/clay-custom.js mirrors the watch drawing code and exposes render() as
window.auraRender, so every scene here is exact and repeatable.
Run: uv run --with pillow tools/make_shots.py   (needs node)
"""
import json
import subprocess
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
STORE = ROOT / "docs" / "store"

NODE = r"""
global.window = {};
const el = () => ({ style: {}, appendChild() {}, setAttribute() {} });
global.document = { createElement: el, head: el(), body: el(), getElementsByTagName: () => [el()], getElementById: () => null };
require(process.argv[1]).call({ EVENTS: {}, on() {} });

const NIGHT = 0x80, BIAS = 100;
const at = (day, h, m) => Math.floor(new Date(2026, 11, day, h, m || 0).getTime() / 1000);
const sun = [at(28, 8, 34), at(28, 17, 54), at(29, 8, 34), at(29, 17, 54)];
const base = { city: 'MADRID', lines: 1, stationSky: 1, windUnit: 0, slots: [6, 9, 7], rowStyle: 0,
  stepGoal: 10000, mode: 2, from: 360, to: 1380, animate: 1, hours: 3, row: 1, theme: 0, accent: -1,
  date: 1, beads: 0, clockfx: 5, h24: true };
const scenes = {
  'sun-path': [11, 24, { layout: 1 }, [14, 2], [[15, 0], [16, 2], [15, 3]]],
  classic: [22, 48, { layout: 0 }, [7, 0], [[6, 0], [6, 2], [6, 2]]],
  station: [11, 47, { layout: 6, mode: 1 }, [18, 2], [[19, 0], [21, 0], [22, 2]]],
  board: [15, 38, { layout: 5, row: 4 }, [27, 0], [[28, 0], [28, 2], [27, 2]]],
  ramp: [9, 15, { layout: 3, mode: 1, row: 2, rowStyle: 1 }, [9, 0], [[13, 0], [17, 0], [21, 2]]]
};
const out = {};
for (const [name, [h, m, set, now, next]] of Object.entries(scenes)) {
  const t = at(28, h, m), dark = c => c | (t < sun[0] || t >= sun[1] ? NIGHT : 0);
  const hourly = [];
  [now, ...next, ...next, now].slice(0, 8).forEach(([c, code]) => hourly.push(c + BIAS, dark(code)));
  const weather = { fetched: t, base: at(28, h), sun, temp: now[0], code: dark(now[1]), fahrenheit: false, hourly };
  const clock = s => { const d = new Date(s * 1000); return d.getHours() + ':' + String(d.getMinutes()).padStart(2, '0'); };
  const draw = step => Array.from(window.auraRender({ settings: Object.assign({}, base, set), weather, now: t,
    frame: step, buildAll: step >= 0, time: clock(t), prev: step >= 0 ? clock(t - 60) : clock(t) }));
  out[name] = [draw(-1), ...Array.from({ length: 28 }, (_, i) => draw(i))];
}
process.stdout.write(JSON.stringify(out));
"""


def screen_palette():
    """The 64 colours as the watch's screen shows them, from the preview's table."""
    src = (ROOT / "src" / "pkjs" / "clay-custom.js").read_text()
    table = src.split("var SCREEN = '")[1].split("'")[0]
    return [tuple(int(table[i + j:i + j + 2], 16) for j in (0, 2, 4)) for i in range(0, 384, 6)]


def main():
    scenes = json.loads(subprocess.run(
        ["node", "-e", NODE, str(ROOT / "src" / "pkjs" / "clay-custom.js")],
        check=True, capture_output=True, text=True, env={"TZ": "Europe/Madrid", "PATH": "/opt/homebrew/bin:/usr/bin:/bin"}).stdout)
    palette = screen_palette()

    def image(pixels):
        out = Image.new("RGB", (200, 228))
        out.putdata([palette[((c >> 22) & 3) * 16 + ((c >> 14) & 3) * 4 + ((c >> 6) & 3)] for c in pixels])
        return out

    for name, (still, *frames) in scenes.items():
        rest = image(still)
        rest.save(STORE / f"emery_{name}.png")
        rest.save(STORE / f"emery_{name}.gif", save_all=True, loop=0, disposal=1, optimize=False,
                  append_images=[image(f) for f in frames] + [rest],
                  duration=[1200] + [90] * len(frames) + [2500])


main()
