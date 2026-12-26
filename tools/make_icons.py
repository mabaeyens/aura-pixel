"""Aura Pixel store icons: a dot-matrix "A" lit on a field of the same dots, over the Aura sky gradient.

The gradient and field follow the Aura LCD icon. The "A" is 7 x 11 dots with two-dot strokes,
like the clock digits in src/c/font.h.
Writes docs/store/icon-80.png and icon-144.png.
Run: uv run --with pillow tools/make_icons.py
"""
from pathlib import Path
from PIL import Image, ImageDraw

OUT = Path(__file__).resolve().parents[1] / "docs" / "store"
A = [0x1C, 0x3E, 0x77, 0x63, 0x63, 0x7F, 0x7F, 0x63, 0x63, 0x63, 0x63]
GRID = 17  # dots per side; the letter sits in the middle of them


def lerp(a, b, k):
    return tuple(int(a[i] + (b[i] - a[i]) * k) for i in range(3))


def master(n=2048):
    glow, mid, deep = (255, 214, 92), (74, 160, 238), (0, 98, 222)
    small = Image.new("RGB", (256, 256))
    px = small.load()
    for y in range(256):
        for x in range(256):
            k = (x + y) / 256
            px[x, y] = lerp(glow, mid, k) if k < 1 else lerp(mid, deep, k - 1)
    sky = small.resize((n, n), Image.BICUBIC)
    img = Image.blend(sky, Image.new("RGB", (n, n), (0, 40, 120)), 0.28)
    d = ImageDraw.Draw(img, "RGBA")
    pitch = n / GRID
    left, top = (GRID - 7) // 2, (GRID - 11) // 2
    lit = {(left + c, top + r) for r, bits in enumerate(A) for c in range(7) if bits & (64 >> c)}

    def dot(i, j, radius, fill, dx=0.0, dy=0.0):
        cx, cy, r = (i + 0.5) * pitch + dx, (j + 0.5) * pitch + dy, pitch * radius
        d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=fill)

    for j in range(GRID):
        for i in range(GRID):
            if (i, j) not in lit:
                base = sky.getpixel((int((i + 0.5) * pitch), int((j + 0.5) * pitch)))
                dot(i, j, 0.24, lerp(base, (255, 255, 255), 0.16))
    for i, j in lit:
        dot(i, j, 0.45, (0, 30, 100, 110), n * 0.006, n * 0.010)
    for i, j in lit:
        dot(i, j, 0.45, (255, 255, 255))
    return img


if __name__ == "__main__":
    m = master()
    for size in (80, 144):
        m.resize((size, size), Image.LANCZOS).save(OUT / f"icon-{size}.png")
