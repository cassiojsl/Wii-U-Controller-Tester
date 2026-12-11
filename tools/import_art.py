"""Imports the hand-drawn controller pictures.

    python3 tools/import_art.py

Reads  assets/art/<source>_source.png
Writes romfs/img/<name>.png and assets/art/<name>.json (hotspots for build_assets.cjs)

Each picture is made of views ("pieces") cut from the drawings: a top view above a
front view, or front and back side by side. Steps: cut away the background, crop each
view, put the views next to each other with a small gap, then shrink to fit the
controller panel (724x540) at zoom 1.
"""
import json
from collections import deque
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage

ROOT = Path(__file__).resolve().parent.parent
MAX_W, MAX_H = 720, 536   # panel inner area, with a little margin
GAP = 24                  # space left between the two views (source px)

# Buttons in source-image pixels: (button, shape, cx, cy, w, h, label).
# Labels are only drawn while lit, because the art already shows them.
STACKED = {
    "gamepad": {
        "background": "light",   # plain light backdrop with a soft shadow
        "split_y": 340,          # rows above this are the top view
        "stick_travel": 26,
        "sticks": {"L": (264, 491), "R": (881, 490)},  # rough; fitted exactly on import
        "spots": [
            ("ZL", "rect", 266, 162, 60, 40, "ZL"),
            ("ZR", "rect", 886, 162, 60, 40, "ZR"),
            ("L", "rect", 258, 210, 74, 36, "L"),
            ("R", "rect", 896, 210, 74, 36, "R"),
            ("StickL", "circle", 264, 491, 62, 62, ""),
            ("StickR", "circle", 881, 490, 62, 62, ""),
            ("Up", "rect", 297, 555, 23, 24, ""),
            ("Down", "rect", 297, 601, 23, 24, ""),
            ("Left", "rect", 273, 578, 24, 23, ""),
            ("Right", "rect", 321, 578, 24, 23, ""),
            ("X", "circle", 857, 549, 28, 28, "X"),
            ("Y", "circle", 825, 578, 28, 28, "Y"),
            ("A", "circle", 890, 578, 28, 28, "A"),
            ("B", "circle", 857, 607, 28, 28, "B"),
            ("Plus", "circle", 825, 655, 22, 22, "+"),
            ("Minus", "circle", 825, 692, 22, 22, "-"),
            ("Home", "circle", 575, 757, 30, 30, "H"),
            ("Tv", "rect", 735, 757, 24, 20, "TV"),
        ],
    },
    "pro": {
        "background": "grid",    # dark backdrop with a 36 px grid
        "grid": 36,
        "split_y": 360,
        "stick_travel": 30,
        "sticks": {"L": (369, 497), "R": (782, 497)},  # rough; fitted exactly on import
        "spots": [
            # Top view: triggers above the bumpers. ZL is on the left, as on the hardware.
            ("ZL", "rect", 309, 135, 48, 80, "ZL"),
            ("ZR", "rect", 843, 135, 48, 80, "ZR"),
            ("L", "rect", 307, 218, 138, 48, "L"),
            ("R", "rect", 845, 218, 138, 48, "R"),
            ("StickL", "circle", 369, 497, 78, 78, ""),
            ("StickR", "circle", 782, 497, 78, 78, ""),
            ("Up", "rect", 442, 564, 34, 32, ""),
            ("Down", "rect", 442, 630, 34, 32, ""),
            ("Left", "rect", 408, 597, 32, 34, ""),
            ("Right", "rect", 476, 597, 32, 34, ""),
            ("X", "circle", 711, 557, 38, 38, "X"),
            ("Y", "circle", 666, 598, 38, 38, "Y"),
            ("A", "circle", 757, 598, 38, 38, "A"),
            ("B", "circle", 711, 638, 38, 38, "B"),
            ("Minus", "circle", 517, 523, 28, 28, "-"),
            ("Home", "circle", 575, 522, 30, 30, "H"),
            ("Plus", "circle", 632, 522, 28, 28, "+"),
        ],
    },
}




def stacked(source, cfg):
    """Top view above the front view, split at cfg["split_y"]."""
    split = cfg["split_y"]
    pieces = []
    for y0, y1 in ((0, split), (split, 10 ** 6)):
        pieces.append({
            "source": source, "box": (0, y0, 10 ** 6, y1),
            "spots": [sp for sp in cfg["spots"] if y0 <= sp[3] < y1],
            "sticks": {k: v for k, v in cfg["sticks"].items() if y0 <= v[1] < y1},
        })
    return {"layout": "column", "stick_travel": cfg["stick_travel"], "fit_sticks": True, "pieces": pieces}


# Wii Remote: front and back side by side. Spots in source pixels, as above.
WIIMOTE_FRONT = {"source": "wiimote", "box": (100, 40, 400, 1110), "spots": [
    ("Up", "rect", 245, 203, 32, 38, ""),
    ("Down", "rect", 245, 279, 32, 38, ""),
    ("Left", "rect", 207, 241, 38, 32, ""),
    ("Right", "rect", 283, 241, 38, 32, ""),
    ("A", "circle", 245, 394, 74, 74, "A"),
    ("Minus", "circle", 176, 557, 40, 40, "-"),
    ("Home", "circle", 245, 557, 44, 44, "H"),
    ("Plus", "circle", 313, 557, 40, 40, "+"),
    ("One", "circle", 245, 815, 52, 52, "1"),
    ("Two", "circle", 245, 901, 52, 52, "2"),
], "sticks": {}}
# "marks": pixel letters added to the drawing (letter, center x, center y, cell size in px).
# The real B trigger has a faint B on its lower lip.
WIIMOTE_BACK = {"source": "wiimote", "box": (470, 40, 780, 1110), "marks": [("B", 619, 341, 4)], "spots": [
    ("B", "rect", 619, 297, 98, 133, "B"),
], "sticks": {}}
NUNCHUK_FRONT = {"source": "nunchuk", "box": (130, 20, 460, 890), "spots": [], "sticks": {"L": (293, 254)}}
NUNCHUK_BACK = {"source": "nunchuk", "box": (560, 20, 910, 890), "spots": [
    ("C", "circle", 721, 142, 92, 62, "C"),
    ("Z", "rect", 725, 252, 150, 96, "Z"),
], "sticks": {}}

CONTROLLERS = {name: stacked(name, cfg) for name, cfg in STACKED.items()}
CONTROLLERS["classic"] = stacked("classic", {
    "split_y": 320, "stick_travel": 30,
    "sticks": {"L": (468, 664), "R": (682, 664)},  # center of each cap, measured
    "spots": [
        # Top view: triggers above the bumpers.
        ("ZL", "rect", 350, 138, 96, 58, ""),
        ("ZR", "rect", 800, 138, 96, 58, ""),
        ("L", "rect", 350, 211, 104, 44, ""),
        ("R", "rect", 802, 211, 104, 44, ""),
        ("Up", "rect", 376, 522, 30, 34, ""),
        ("Down", "rect", 376, 578, 30, 34, ""),
        ("Left", "rect", 348, 550, 34, 30, ""),
        ("Right", "rect", 404, 550, 34, 30, ""),
        ("X", "circle", 775, 510, 44, 44, "X"),
        ("Y", "circle", 717, 552, 44, 44, "Y"),
        ("A", "circle", 830, 551, 44, 44, "A"),
        ("B", "circle", 775, 598, 44, 44, "B"),
        ("Minus", "circle", 528, 550, 26, 26, "-"),
        ("Home", "circle", 575, 549, 30, 30, "H"),
        ("Plus", "circle", 623, 550, 26, 26, "+"),
    ],
})
CONTROLLERS["classic"]["fit_sticks"] = False
# The original Classic Controller: same buttons as the Pro, a different shape.
CONTROLLERS["classic_original"] = stacked("classic_original", {
    "split_y": 420, "stick_travel": 30,
    "sticks": {"L": (478, 697), "R": (652, 697)},  # center of each cap
    "spots": [
        ("L", "rect", 343, 131, 136, 44, ""),
        ("ZL", "circle", 487, 130, 48, 48, ""),
        ("ZR", "circle", 661, 130, 48, 48, ""),
        ("R", "rect", 801, 131, 136, 44, ""),
        ("Up", "rect", 371, 567, 28, 34, ""),
        ("Down", "rect", 371, 629, 28, 34, ""),
        ("Left", "rect", 340, 597, 34, 28, ""),
        ("Right", "rect", 402, 597, 34, 28, ""),
        ("X", "circle", 768, 551, 52, 52, "X"),
        ("Y", "circle", 705, 598, 52, 52, "Y"),
        ("A", "circle", 829, 600, 52, 52, "A"),
        ("B", "circle", 765, 647, 52, 52, "B"),
        ("Minus", "circle", 519, 597, 26, 26, "-"),
        ("Home", "circle", 568, 597, 28, 28, "H"),
        ("Plus", "circle", 616, 597, 26, 26, "+"),
    ],
})
CONTROLLERS["classic_original"]["fit_sticks"] = False
# GameCube: L/R/Z on the top view; the C-stick is the right stick, START is Plus.
CONTROLLERS["gamecube"] = stacked("gamecube", {
    "split_y": 370, "stick_travel": 30,
    "sticks": {"L": (387, 543), "R": (678, 679)},  # center of each cap, measured
    "spots": [
        ("L", "rect", 355, 125, 100, 70, "L"),
        ("R", "rect", 785, 125, 100, 70, "R"),
        ("Z", "rect", 792, 197, 100, 36, "Z"),
        ("Up", "rect", 474, 652, 26, 28, ""),
        ("Down", "rect", 474, 705, 26, 28, ""),
        ("Left", "rect", 448, 678, 28, 26, ""),
        ("Right", "rect", 500, 678, 28, 26, ""),
        ("Plus", "circle", 576, 545, 28, 28, "S"),
        ("A", "circle", 765, 545, 72, 72, "A"),
        ("B", "circle", 696, 578, 44, 44, "B"),
        ("X", "rect", 832, 530, 40, 70, "X"),
        ("Y", "rect", 745, 478, 72, 40, "Y"),
    ],
})
CONTROLLERS["gamecube"]["fit_sticks"] = False
CONTROLLERS["wiimote"] = {"layout": "row", "stick_travel": 0, "pieces": [WIIMOTE_FRONT, WIIMOTE_BACK]}
CONTROLLERS["wiimote_nunchuk"] = {"layout": "row", "stick_travel": 34, "fit_sticks": True,
                                  "pieces": [WIIMOTE_FRONT, WIIMOTE_BACK, NUNCHUK_FRONT, NUNCHUK_BACK]}

# How each drawing's backdrop looks.
BACKGROUNDS = {
    "gamepad": {"background": "light"},
    "pro": {"background": "grid", "grid": 36},
    "classic": {"background": "alpha", "despeckle": True},  # transparent, with stray specks around
    "classic_original": {"background": "alpha", "despeckle": True},
    "gamecube": {"background": "alpha", "despeckle": True},
    "wiimote": {"background": "alpha"},  # already transparent
    "nunchuk": {"background": "alpha"},
}


def border_seeds(h, w):
    return deque([(x, 0) for x in range(w)] + [(x, h - 1) for x in range(w)] +
                 [(0, y) for y in range(h)] + [(w - 1, y) for y in range(h)])


def flood(is_bg_like):
    """Background = pixels that look like background and touch the border through each other."""
    h, w = is_bg_like.shape
    bg = np.zeros((h, w), bool)
    todo = border_seeds(h, w)
    while todo:
        x, y = todo.popleft()
        if 0 <= x < w and 0 <= y < h and not bg[y, x] and is_bg_like[y, x]:
            bg[y, x] = True
            todo.extend(((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)))
    return bg


def light_background(rgb):
    """Light backdrop: fill the bright area, then peel the soft shadow up to the dark outline."""
    lum = (rgb[..., 0] * 3 + rgb[..., 1] * 6 + rgb[..., 2]) // 10
    bg = flood(lum > 80)
    for _ in range(6):
        near = np.zeros_like(bg)
        near[1:] |= bg[:-1]; near[:-1] |= bg[1:]; near[:, 1:] |= bg[:, :-1]; near[:, :-1] |= bg[:, 1:]
        bg |= near & (lum >= 50)
    return bg


def grid_background(rgb, period, tolerance=10, enclosed=()):
    """Grid backdrop: learn one grid cell from the image border, then fill what matches it."""
    h, w, _ = rgb.shape
    yy, xx = np.mgrid[0:h, 0:w]
    edge = (xx < 50) | (xx >= w - 50) | (yy < 50) | (yy >= h - 50)
    cell = np.zeros((period, period, 3))
    for i in range(period):
        for j in range(period):
            cell[i, j] = np.median(rgb[edge & (yy % period == i) & (xx % period == j)], axis=0)
    diff = np.abs(rgb - cell[yy % period, xx % period]).max(axis=2)
    like = diff <= tolerance
    like[:2] = like[-2:] = True        # the outermost rows and columns are
    like[:, :2] = like[:, -2:] = True  # always backdrop, even if they don't match
    bg = flood(like)
    for x0, y0, x1, y1 in enclosed:
        # Backdrop the flood could not reach (e.g. inside a cable loop): clear the
        # pixels inside the given box. A tighter match keeps the dark cable.
        box = np.zeros_like(like)
        box[y0:y1, x0:x1] = True
        parts, count = ndimage.label((diff <= 4) & ~bg & box)
        size = ndimage.sum(np.ones_like(like), parts, range(1, count + 1))
        bg |= np.isin(parts, 1 + np.nonzero(size > 200)[0])
        # Then drop the specks of grid line left floating in the box.
        bits, count = ndimage.label(~bg & box)
        size = ndimage.sum(np.ones_like(like), bits, range(1, count + 1))
        bg |= np.isin(bits, 1 + np.nonzero(size < 40)[0])
    return bg


def stick_center(gray, est, radius=44, dark=25):
    """Exact stick center: fit a circle to the dark ring around the stick near `est`."""
    cx, cy = est
    ys, xs = np.mgrid[cy - radius:cy + radius + 1, cx - radius:cx + radius + 1]
    win = gray[cy - radius:cy + radius + 1, cx - radius:cx + radius + 1]
    ring = (win < dark) & ((xs - cx) ** 2 + (ys - cy) ** 2 <= radius * radius)
    x, y = xs[ring].astype(float), ys[ring].astype(float)
    # x^2 + y^2 = 2ax + 2by + c  ->  center (a, b)
    (a, b, _), *_ = np.linalg.lstsq(np.c_[2 * x, 2 * y, np.ones_like(x)], x * x + y * y, rcond=None)
    return float(a), float(b)


_sources = {}


def load_source(source):
    """Drawing as RGBA with the backdrop cut away, plus its gray levels. Cached."""
    if source not in _sources:
        image = Image.open(ROOT / f"assets/art/{source}_source.png")
        rgb = np.asarray(image.convert("RGB")).astype(int)
        gray = (rgb[..., 0] * 3 + rgb[..., 1] * 6 + rgb[..., 2]) // 10
        cfg = BACKGROUNDS[source]
        if cfg["background"] == "alpha":
            rgba = np.array(image.convert("RGBA"))
            if cfg.get("despeckle"):
                # Keep only the big pieces (the views); loose specks would widen the crop.
                parts, count = ndimage.label(rgba[..., 3] > 0)
                size = ndimage.sum(np.ones(parts.shape), parts, range(1, count + 1))
                rgba[np.isin(parts, 1 + np.nonzero(size < 500)[0]), 3] = 0
            _sources[source] = (rgba, gray)
            return _sources[source]
        if cfg["background"] == "light":
            bg = light_background(rgb)
        else:
            bg = grid_background(rgb, cfg["grid"], cfg.get("tolerance", 10), cfg.get("enclosed", ()))
        rgba = np.dstack([rgb, np.where(bg, 0, 255)]).astype(np.uint8)
        _sources[source] = (rgba, gray)
    return _sources[source]


# Pixel letters for "marks", drawn cell by cell so the strokes stay straight.
MARK_GLYPHS = {
    "B": ["####.",
          "#...#",
          "#...#",
          "####.",
          "#...#",
          "#...#",
          "####."],
}


def add_marks(rgba, marks):
    """Faint embossed letters: a dark copy one cell lower, under a slightly lighter letter."""
    image = Image.fromarray(np.ascontiguousarray(rgba))
    draw = ImageDraw.Draw(image)
    for text, x, y, cell in marks:
        rows = MARK_GLYPHS[text]
        left, top = x - len(rows[0]) * cell / 2, y - len(rows) * cell / 2
        for dy, color in ((cell / 2, (14, 16, 22, 255)), (0, (104, 112, 130, 255))):
            for r, row in enumerate(rows):
                for c, on in enumerate(row):
                    if on == "#":
                        x0, y0 = left + c * cell, top + r * cell + dy
                        draw.rectangle([x0, y0, x0 + cell - 1, y0 + cell - 1], fill=color)
    return np.asarray(image)


def import_one(name, cfg):
    # Crop every piece to what is left of the drawing inside its box.
    crops = []
    for piece in cfg["pieces"]:
        rgba, gray = load_source(piece["source"])
        h, w = gray.shape
        x0, y0, x1, y1 = piece["box"]
        x1, y1 = min(x1, w), min(y1, h)
        if piece.get("marks"):
            rgba = add_marks(rgba, piece["marks"])
        ys, xs = np.nonzero(rgba[y0:y1, x0:x1, 3])
        left, top = x0 + xs.min(), y0 + ys.min()
        right, bottom = x0 + xs.max() + 1, y0 + ys.max() + 1
        crops.append((piece, rgba[top:bottom, left:right], left, top, gray))

    # Place the pieces in a row or a column, centered across, with a gap between.
    row = cfg["layout"] == "row"
    sizes = [(c.shape[1], c.shape[0]) for _, c, *_ in crops]
    along = sum(s[0] if row else s[1] for s in sizes) + GAP * (len(crops) - 1)
    across = max(s[1] if row else s[0] for s in sizes)
    w, h = (along, across) if row else (across, along)
    canvas = np.zeros((h, w, 4), np.uint8)
    offsets, pos = [], 0
    for (piece, crop, left, top, gray), (pw, ph) in zip(crops, sizes):
        ox, oy = (pos, (h - ph) // 2) if row else ((w - pw) // 2, pos)
        canvas[oy:oy + ph, ox:ox + pw] = crop
        offsets.append((ox - left, oy - top))  # source pixel + offset = canvas pixel
        pos += (pw if row else ph) + GAP

    scale = min(MAX_W / w, MAX_H / h, 1.0)
    out_w, out_h = round(w * scale), round(h * scale)
    Image.fromarray(canvas, "RGBA").resize((out_w, out_h), Image.LANCZOS).save(ROOT / f"romfs/img/{name}.png")

    spots, sticks = [], {}
    for (piece, _, _, _, gray), (dx, dy) in zip(crops, offsets):
        norm = lambda x, y: ((x + dx) / w, (y + dy) / h)
        for side, est in piece["sticks"].items():
            center = stick_center(gray, est) if cfg.get("fit_sticks") else est
            sticks[side] = dict(zip(("cx", "cy"), norm(*center)))
        for btn, shape, cx, cy, sw, sh, label in piece["spots"]:
            if btn in ("StickL", "StickR"):
                cx, cy = (sticks[btn[-1]]["cx"] * w - dx, sticks[btn[-1]]["cy"] * h - dy)
            x, y = norm(cx, cy)
            spots.append({"btn": btn, "shape": shape, "cx": x, "cy": y, "w": sw / w, "h": sh / h, "label": label})
    spec = {"aspect": w / h, "spots": spots, "sticks": sticks,
            "stickRadius": cfg["stick_travel"] / w, "handDrawn": True}
    (ROOT / f"assets/art/{name}.json").write_text(json.dumps(spec, indent=1) + "\n")
    print(f"{name}: {out_w}x{out_h} (scale {scale:.3f})")


def main():
    for name, cfg in CONTROLLERS.items():
        import_one(name, cfg)


if __name__ == "__main__":
    main()
