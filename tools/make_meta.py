#!/usr/bin/env python3
"""Makes the menu icon and the boot screens from the app's own art and font.

  meta/icon.png       128x128  the user's GamePad drawing on a dark framed tile
  meta/splash_tv.png  1280x720 the app name over the controllers in pixel art
  meta/splash_drc.png 854x480  the same, for the GamePad screen

Run after tools/import_art.py (it reads romfs/img/gamepad.png). Needs Pillow.
"""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
FONT = ROOT / "romfs/fonts/Galmuri11-Bold.ttf"

# Theme colors (src/ui/theme.hpp).
BG = (15, 18, 26)
GRID = (20, 24, 34)
OUTLINE = (7, 9, 14)
TEXT = (236, 240, 250)
CYAN = (62, 232, 255)


def backdrop(w, h, cell):
    """Dark background with the faint grid the app draws behind everything."""
    im = Image.new("RGBA", (w, h), BG + (255,))
    d = ImageDraw.Draw(im)
    for x in range(cell - 1, w, cell):
        d.rectangle([x, 0, x + 1, h], fill=GRID)
    for y in range(cell - 1, h, cell):
        d.rectangle([0, y, w, y + 1], fill=GRID)
    return im


def gamepad_front():
    """Front view of the GamePad drawing: the part below the top view."""
    art = Image.open(ROOT / "romfs/img/gamepad.png").convert("RGBA")
    alpha = art.getchannel("A").point(lambda a: 255 if a else 0)
    rows = [y for y in range(art.height) if alpha.crop((0, y, art.width, y + 1)).getbbox()]
    gap = next(rows[i] for i in range(1, len(rows)) if rows[i] - rows[i - 1] > 1)
    front = art.crop((0, gap, art.width, art.height))
    return front.crop(front.getbbox())


def make_icon():
    size, scale = 128, 4  # drawn 4x larger, then reduced for smooth edges
    big = size * scale
    # Lighter slate at the top fading down, so the dark GamePad stands out.
    tile = Image.new("RGBA", (big, big))
    top, bottom = (66, 76, 100), (24, 28, 40)
    d = ImageDraw.Draw(tile)
    for y in range(big):
        t = y / (big - 1)
        d.line([(0, y), (big, y)], fill=tuple(round(a + (b - a) * t) for a, b in zip(top, bottom)))
    pad = gamepad_front()
    w = big - 14 * scale
    pad = pad.resize((w, round(pad.height * w / pad.width)), Image.LANCZOS)
    tile.alpha_composite(pad, ((big - pad.width) // 2, (big - pad.height) // 2))
    # Round the corners so the menu shows a rounded tile.
    mask = Image.new("L", (big, big), 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, big - 1, big - 1], radius=20 * scale, fill=255)
    tile.putalpha(mask)
    tile.resize((size, size), Image.LANCZOS).save(ROOT / "meta/icon.png")


# Views of each controller in romfs/img for the boot screens: (file, crop box or None).
CONTROLLER_VIEWS = [
    ("gamepad.png", (0, 166, 706, 536)),        # front, below the top view
    ("pro.png", (0, 211, 577, 536)),
    ("wiimote.png", (0, 0, 137, 536)),         # front, left of the back view
    ("wiimote_nunchuk.png", (292, 0, 452, 536)),  # Nunchuk from the front
    ("classic.png", (0, 178, 542, 536)),
    ("gamecube.png", (0, 223, 419, 536)),
]


def pixelate(im, height, cell):
    """Shrinks a drawing to `height` px made of `cell`-sized square pixels, lightened a little."""
    small_h = max(1, round(height / cell))
    small = im.resize((max(1, round(im.width * small_h / im.height)), small_h), Image.LANCZOS)
    alpha = small.getchannel("A").point(lambda a: 255 if a >= 128 else 0)
    small.putalpha(alpha)
    small = small.crop(alpha.getbbox())  # stray specks too small to keep would leave empty margins
    alpha = small.getchannel("A")
    # Slightly lighter, so the dark controllers read on the dark screen without an outline.
    rgb = small.convert("RGB").point(lambda v: min(255, round(v * 1.35 + 14)))
    rgb.putalpha(alpha)
    return rgb.resize((rgb.width * cell, rgb.height * cell), Image.NEAREST)


def draw_controllers(im, cx, cy, height, cell):
    """The controllers in a row, as pixel art, centered on (cx, cy)."""
    pics = []
    for name, box in CONTROLLER_VIEWS:
        art = Image.open(ROOT / "romfs/img" / name).convert("RGBA")
        if box:
            art = art.crop(box)
        art = art.crop(art.getchannel("A").point(lambda a: 255 if a >= 128 else 0).getbbox())  # ignore faint edges
        # Tall, narrow controllers get less height so all of them look about the same size.
        h = height if art.width >= art.height else round(height * 1.25)
        pics.append(pixelate(art, h, cell))
    gap = 4 * cell
    x = cx - (sum(p.width for p in pics) + gap * (len(pics) - 1)) / 2
    for p in pics:
        im.alpha_composite(p, (round(x), round(cy - p.height / 2)))
        x += p.width + gap


def make_splash(w, h, name):
    """The app name, "U" in cyan and the rest white with a dark edge like the logo,
    over the controllers in pixel art."""
    im = backdrop(w, h, round(36 * h / 720))
    d = ImageDraw.Draw(im)
    font = ImageFont.truetype(str(FONT), round(84 * h / 720))
    parts = [("Wii ", TEXT), ("U ", CYAN), ("Controller Tester", TEXT)]
    widths = [d.textlength(t, font=font) for t, _ in parts]
    x, y = (w - sum(widths)) / 2, h * 0.38
    edge = max(2, round(4 * h / 720))
    for (text, color), tw in zip(parts, widths):
        d.text((x, y), text, font=font, fill=color, anchor="lm", stroke_width=edge, stroke_fill=OUTLINE)
        x += tw
    draw_controllers(im, w / 2, h * 0.66, round(110 * h / 720), max(2, round(4 * h / 720)))
    im.convert("RGB").save(ROOT / "meta" / name)


if __name__ == "__main__":
    make_icon()
    make_splash(1280, 720, "splash_tv.png")
    make_splash(854, 480, "splash_drc.png")
    print("built meta/icon.png, meta/splash_tv.png, meta/splash_drc.png")
