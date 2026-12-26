"""Aura Pixel listing banner (720 x 320): a dusk sky with a field of square dots, the name, and two watches.

Writes docs/store/banner.png from two of the store screenshots there.
The title is drawn from the face's own 5 x 7 bitmaps in src/c/font.h; the rest is Arial Bold from macOS.
Run: uv run --with pillow tools/make_banner.py
"""
import re
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageFilter

ROOT = Path(__file__).resolve().parents[1]
STORE = ROOT / "docs" / "store"
FONT = "/System/Library/Fonts/Supplemental/Arial Bold.ttf"
W, H = 720, 320
SS = 2  # draw at 2x and downsample for clean edges


def lerp(a, b, k):
    return tuple(int(a[i] + (b[i] - a[i]) * k) for i in range(3))


def background():
    img = Image.new("RGB", (W * SS, H * SS))
    px = img.load()
    # night blue, violet, sunset orange: the sky the face paints through the day
    c0, c1, c2 = (8, 18, 64), (98, 36, 110), (236, 112, 70)
    for y in range(H * SS):
        for x in range(W * SS):
            t = (x / (W * SS)) * 0.55 + (y / (H * SS)) * 0.6
            px[x, y] = lerp(c0, c1, t / 0.55) if t < 0.55 else lerp(c1, c2, min(1, (t - 0.55) / 0.6))
    over = Image.new("RGBA", img.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(over)
    step, r = 20 * SS, 6 * SS
    for gy in range(step // 2, H * SS, step):
        for gx in range(step // 2, W * SS, step):
            d.rectangle([gx, gy, gx + r, gy + r], fill=(255, 255, 255, 18))
    img.paste(over, (0, 0), over)
    return img


def glyphs():
    """Letter to seven rows of five bits, read from the face's font."""
    src = (ROOT / "src" / "c" / "font.h").read_text()
    rows = re.findall(r"\{([^{}]*)\},\s*//", src.split("FONT[][7]")[1].split("};\n")[0] + "};")
    chars = re.search(r'FONT_CHARS\[\] = "(.*?)";', src).group(1)
    return {c: [int(v, 0) for v in rows[i].split(",")] for i, c in enumerate(chars[:36])}


def dot_text(draw, text, x, y, cell, font):
    for ch in text:
        for r, bits in enumerate(font.get(ch, [])):
            for c in range(5):
                if bits & (16 >> c):
                    left, top = (x + c * cell) * SS, (y + r * cell) * SS
                    draw.rectangle([left, top, left + (cell - 1) * SS - 1, top + (cell - 1) * SS - 1], fill="white")
        x += 6 * cell


def watch(shot, scale=0.86):
    s = Image.open(STORE / shot).convert("RGB")
    s = s.resize((round(s.width * scale * SS), round(s.height * scale * SS)), Image.NEAREST)
    pad = 10 * SS
    w, h = s.width + 2 * pad, s.height + 2 * pad
    body = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(body)
    d.rounded_rectangle([0, 0, w - 1, h - 1], radius=17 * SS, fill=(24, 24, 28, 255))
    d.rounded_rectangle([2 * SS, 2 * SS, w - 1 - 2 * SS, h - 1 - 2 * SS], radius=15 * SS, outline=(70, 70, 78, 255), width=SS)
    body.paste(s, (pad, pad))
    return body


def main():
    img = background().convert("RGBA")
    # Sun path and Classic, side by side
    shots = [watch("emery_sun-path.png"), watch("emery_classic.png")]
    for body, x, y in zip(shots, (296, 502), (64, 40)):
        shadow = Image.new("RGBA", img.size, (0, 0, 0, 0))
        ImageDraw.Draw(shadow).rounded_rectangle(
            [x * SS + 4 * SS, y * SS + 10 * SS, x * SS + body.width + 4 * SS, y * SS + body.height + 10 * SS],
            radius=17 * SS, fill=(5, 5, 30, 130))
        img.alpha_composite(shadow.filter(ImageFilter.GaussianBlur(9 * SS)))
        img.alpha_composite(body, (x * SS, y * SS))
    d = ImageDraw.Draw(img)
    font = glyphs()
    dot_text(d, "AURA", 34, 58, 8, font)
    dot_text(d, "PIXEL", 34, 124, 8, font)
    sub = ImageFont.truetype(FONT, 17 * SS)
    small = ImageFont.truetype(FONT, 14 * SS)
    d.text((34 * SS, 200 * SS), "Pixel weather, three layouts,", font=sub, fill="white")
    d.text((34 * SS, 224 * SS), "made your way.", font=sub, fill="white")
    d.text((34 * SS, 278 * SS), "Pebble Time 2   |   Free", font=small, fill=(255, 220, 190))
    img.convert("RGB").resize((W, H), Image.LANCZOS).save(STORE / "banner.png")


main()
