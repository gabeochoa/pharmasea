#!/usr/bin/env python3
"""
Generate 19 crisp 128x128 illustrated pub drink/cocktail icons, save them to
resources/images/drinks/<name>.png, and pack resources/images/drinks_atlas.png
+ resources/config/drinks_atlas.json.
"""

import json
import os
from PIL import Image, ImageDraw, ImageFilter

ROOT = os.path.join(os.path.dirname(__file__), "..")
DRINKS_DIR = os.path.join(ROOT, "resources", "images", "drinks")
ATLAS_PNG = os.path.join(ROOT, "resources", "images", "drinks_atlas.png")
ATLAS_JSON = os.path.join(ROOT, "resources", "config", "drinks_atlas.json")

S = 256  # Supersampled canvas, downscaled to 128x128 with Lanczos
OUT = 128
INK = (34, 20, 16, 255)
GLASS_EDGE = (232, 240, 246, 210)
GLASS_HI = (255, 255, 255, 165)


def draw_citrus_wheel(d: ImageDraw.ImageDraw, cx: int, cy: int, r: int, rind, flesh):
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=rind, outline=INK, width=4)
    ri = int(r * 0.78)
    d.ellipse([cx - ri, cy - ri, cx + ri, cy + ri], fill=flesh)
    # Segments
    for deg in range(0, 360, 45):
        import math
        rad = math.radians(deg)
        d.line([(cx, cy), (cx + int(ri * math.cos(rad)), cy + int(ri * math.sin(rad)))],
               fill=(255, 252, 235, 190), width=2)
    d.ellipse([cx - 3, cy - 3, cx + 3, cy + 3], fill=(255, 252, 235, 230))


def draw_cherry(d: ImageDraw.ImageDraw, cx: int, cy: int, r: int = 15):
    d.arc([cx - 6, cy - r - 28, cx + 26, cy + 4], start=180, end=310, fill=(92, 48, 30, 255), width=4)
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(208, 32, 44, 255), outline=INK, width=4)
    d.ellipse([cx - r // 2, cy - r // 2, cx - r // 2 + 7, cy - r // 2 + 7], fill=(255, 180, 185, 220))


def draw_ice_cubes(d: ImageDraw.ImageDraw, cubes: list[tuple[int, int, int]]):
    for x, y, sz in cubes:
        d.rounded_rectangle([x, y, x + sz, y + sz], radius=5,
                            fill=(235, 246, 255, 145), outline=(255, 255, 255, 190), width=3)


def draw_straw(d: ImageDraw.ImageDraw, x0: int, y0: int, x1: int, y1: int, col=(236, 76, 66, 255)):
    d.line([(x0, y0), (x1, y1)], fill=INK, width=14)
    d.line([(x0, y0), (x1, y1)], fill=col, width=8)


def draw_mint_leaf(d: ImageDraw.ImageDraw, cx: int, cy: int, dx: int, dy: int):
    pts = [(cx, cy), (cx + dx // 2 - dy // 3, cy + dy // 2 + dx // 3),
           (cx + dx, cy + dy), (cx + dx // 2 + dy // 3, cy + dy // 2 - dx // 3)]
    d.polygon(pts, fill=(64, 174, 82, 255), outline=INK)
    d.line([(cx, cy), (cx + int(dx * 0.8), cy + int(dy * 0.8))], fill=(140, 226, 138, 220), width=2)


def draw_highball(d, liq_top, liq_bot, foam=None, ice=True, bubbles=False, straw=None,
                  citrus=None, mint=False, celery=False, salt=False):
    if straw:
        draw_straw(d, 152, 26, 128, 170, straw)
    if celery:
        d.polygon([(146, 26), (166, 30), (144, 185), (128, 185)], fill=(122, 192, 84, 255), outline=INK)
        d.ellipse([136, 14, 162, 38], fill=(92, 168, 66, 255), outline=INK, width=3)
        d.ellipse([156, 18, 180, 42], fill=(112, 188, 78, 255), outline=INK, width=3)
    if citrus:
        draw_citrus_wheel(d, 176, 64, 28, citrus[0], citrus[1])

    # Tapered tall glass body
    glass_pts = [(70, 56), (186, 56), (170, 224), (86, 224)]
    d.polygon(glass_pts, fill=(215, 232, 242, 75), outline=INK)

    # Liquid fill (horizontal bands for smooth gradient)
    top_y, bot_y = 82, 214
    steps = 16
    for i in range(steps):
        t0, t1 = i / steps, (i + 1) / steps
        y0 = int(top_y + (bot_y - top_y) * t0)
        y1 = int(top_y + (bot_y - top_y) * t1) + 1
        frac0 = (y0 - 56) / (224 - 56)
        frac1 = (y1 - 56) / (224 - 56)
        lx0, rx0 = int(75 + 15 * frac0), int(181 - 15 * frac0)
        lx1, rx1 = int(75 + 15 * frac1), int(181 - 15 * frac1)
        col = tuple(int(liq_top[c] * (1 - t0) + liq_bot[c] * t0) for c in range(3)) + (245,)
        d.polygon([(lx0, y0), (rx0, y0), (rx1, y1), (lx1, y1)], fill=col)

    if ice:
        draw_ice_cubes(d, [(92, 92, 30), (128, 114, 28), (98, 142, 28)])
    if bubbles:
        for bx, by, br in [(102, 188, 4), (138, 166, 5), (118, 132, 4), (150, 120, 3), (112, 102, 4)]:
            d.ellipse([bx - br, by - br, bx + br, by + br], fill=(255, 255, 255, 175))
    if mint:
        draw_mint_leaf(d, 108, 76, -26, -28)
        draw_mint_leaf(d, 122, 74, 24, -30)
    if foam:
        for fx, fy, fr in [(92, 76, 18), (116, 70, 22), (144, 72, 20), (164, 78, 16)]:
            d.ellipse([fx - fr, fy - fr, fx + fr, fy + fr], fill=foam, outline=INK, width=3)

    # Thick glass base & outline
    d.polygon([(85, 208), (171, 208), (170, 224), (86, 224)], fill=(225, 240, 248, 150))
    d.line(glass_pts + [glass_pts[0]], fill=INK, width=6, joint="curve")
    # Rim & specular streak
    d.ellipse([70, 48, 186, 66], outline=INK, width=5)
    d.line([(86, 76), (96, 196)], fill=GLASS_HI, width=8)


def draw_rocks(d, liq_top, liq_bot, citrus=None, cherry=False, ice=True):
    if citrus:
        draw_citrus_wheel(d, 178, 92, 28, citrus[0], citrus[1])
    glass_pts = [(58, 86), (198, 86), (186, 220), (70, 220)]
    d.polygon(glass_pts, fill=(215, 232, 242, 75))
    top_y, bot_y = 114, 204
    for i in range(12):
        t0, t1 = i / 12, (i + 1) / 12
        y0 = int(top_y + (bot_y - top_y) * t0)
        y1 = int(top_y + (bot_y - top_y) * t1) + 1
        col = tuple(int(liq_top[c] * (1 - t0) + liq_bot[c] * t0) for c in range(3)) + (245,)
        d.rectangle([66, y0, 190, y1], fill=col)
    if ice:
        draw_ice_cubes(d, [(86, 126, 38), (128, 138, 34)])
    if cherry:
        draw_cherry(d, 114, 108, 14)
    d.polygon([(70, 202), (186, 202), (186, 220), (70, 220)], fill=(230, 242, 248, 165))
    d.line(glass_pts + [glass_pts[0]], fill=INK, width=6, joint="curve")
    d.ellipse([58, 78, 198, 96], outline=INK, width=5)
    d.line([(76, 104), (82, 194)], fill=GLASS_HI, width=8)


def draw_martini(d, liq_col, garnish="lime", salted=False, coupe=False):
    if garnish == "lime":
        draw_citrus_wheel(d, 188, 66, 26, (56, 152, 58, 255), (170, 232, 108, 255))
    elif garnish == "lemon":
        draw_citrus_wheel(d, 188, 66, 26, (236, 198, 42, 255), (255, 242, 140, 255))
    elif garnish == "cherry":
        draw_cherry(d, 150, 72, 15)

    # Stem & foot
    d.line([(128, 142), (128, 218)], fill=INK, width=12)
    d.line([(128, 142), (128, 218)], fill=(225, 238, 246, 230), width=6)
    d.ellipse([82, 208, 174, 228], fill=(220, 236, 244, 210), outline=INK, width=5)

    if coupe:
        # Wide rounded margarita/coupe bowl
        d.pieslice([48, 28, 208, 156], start=0, end=180, fill=(215, 232, 242, 95), outline=INK, width=6)
        d.pieslice([58, 44, 198, 148], start=0, end=180, fill=liq_col)
        d.ellipse([48, 56, 208, 78], fill=(240, 248, 252, 90), outline=INK, width=5)
        if salted:
            for sx in range(54, 204, 10):
                d.ellipse([sx - 3, 56, sx + 3, 62], fill=(252, 250, 244, 235))
    else:
        # Classic V-martini cone
        bowl = [(46, 62), (210, 62), (128, 152)]
        liq = [(64, 78), (192, 78), (128, 144)]
        d.polygon(bowl, fill=(215, 232, 242, 85))
        d.polygon(liq, fill=liq_col)
        d.line(bowl + [bowl[0]], fill=INK, width=6, joint="curve")
        d.ellipse([46, 54, 210, 72], outline=INK, width=5)
    d.line([(72, 78), (104, 118)], fill=GLASS_HI, width=7)


def draw_beer_mug(d):
    # Handle
    d.arc([158, 86, 216, 178], start=-90, end=90, fill=INK, width=22)
    d.arc([162, 90, 212, 174], start=-90, end=90, fill=(230, 240, 246, 220), width=12)
    # Mug body
    d.rounded_rectangle([54, 68, 176, 222], radius=14, fill=(238, 168, 36, 255), outline=INK, width=6)
    # Amber bottom gradient
    d.rounded_rectangle([60, 140, 170, 216], radius=10, fill=(208, 122, 18, 180))
    # Flutes
    for fx in (84, 115, 146):
        d.line([(fx, 104), (fx, 204)], fill=(255, 224, 120, 120), width=8)
    # Frothy foam crown
    for fx, fy, fr in [(72, 66, 24), (104, 54, 28), (138, 58, 26), (164, 68, 22)]:
        d.ellipse([fx - fr, fy - fr, fx + fr, fy + fr], fill=(255, 250, 236, 255), outline=INK, width=5)
    d.ellipse([66, 54, 168, 84], fill=(255, 250, 236, 255))
    d.line([(68, 96), (68, 198)], fill=GLASS_HI, width=7)


def draw_champagne(d):
    d.line([(128, 162), (128, 222)], fill=INK, width=10)
    d.line([(128, 162), (128, 222)], fill=(230, 240, 246, 230), width=5)
    d.ellipse([88, 214, 168, 230], fill=(225, 238, 246, 220), outline=INK, width=5)
    flute = [(94, 34), (162, 34), (150, 164), (106, 164)]
    d.polygon(flute, fill=(230, 242, 248, 85))
    liq = [(99, 64), (157, 64), (148, 158), (108, 158)]
    d.polygon(liq, fill=(248, 226, 134, 240))
    for bx, by, br in [(118, 140, 4), (134, 124, 4), (122, 102, 5), (138, 84, 4), (126, 72, 3)]:
        d.ellipse([bx - br, by - br, bx + br, by + br], fill=(255, 255, 240, 210))
    d.line(flute + [flute[0]], fill=INK, width=6, joint="curve")
    d.ellipse([94, 28, 162, 42], outline=INK, width=5)
    d.line([(106, 54), (112, 146)], fill=GLASS_HI, width=6)


def draw_moscow_mule(d):
    draw_citrus_wheel(d, 174, 72, 26, (52, 146, 56, 255), (166, 228, 104, 255))
    draw_mint_leaf(d, 108, 72, -24, -26)
    # Copper handle
    d.arc([162, 94, 216, 180], start=-90, end=90, fill=INK, width=20)
    d.arc([166, 98, 212, 176], start=-90, end=90, fill=(212, 122, 74, 255), width=11)
    # Hammered copper mug body
    d.rounded_rectangle([58, 76, 176, 218], radius=16, fill=(198, 102, 58, 255), outline=INK, width=6)
    d.rounded_rectangle([68, 86, 122, 208], radius=10, fill=(232, 142, 92, 160))
    d.ellipse([58, 68, 176, 88], fill=(156, 76, 40, 255), outline=INK, width=5)
    draw_ice_cubes(d, [(86, 62, 26), (118, 58, 28)])
    d.line([(76, 96), (76, 198)], fill=(255, 218, 182, 190), width=8)


def draw_pina_colada(d):
    draw_straw(d, 146, 22, 126, 160, (242, 96, 134, 255))
    # Pineapple wedge
    d.polygon([(164, 46), (210, 68), (176, 98)], fill=(248, 208, 56, 255), outline=INK)
    # Hurricane glass
    d.line([(128, 182), (128, 218)], fill=INK, width=14)
    d.ellipse([84, 208, 172, 228], fill=(225, 238, 246, 215), outline=INK, width=5)
    d.ellipse([66, 56, 190, 192], fill=(252, 242, 204, 245), outline=INK, width=6)
    d.ellipse([76, 50, 180, 74], fill=(255, 252, 238, 255), outline=INK, width=5)
    draw_cherry(d, 108, 62, 13)
    d.line([(86, 86), (92, 162)], fill=GLASS_HI, width=8)


def draw_aperol_spritz(d):
    draw_citrus_wheel(d, 178, 68, 28, (238, 128, 24, 255), (255, 178, 64, 255))
    d.line([(128, 162), (128, 220)], fill=INK, width=10)
    d.ellipse([84, 210, 172, 228], fill=(225, 238, 246, 215), outline=INK, width=5)
    # Wine balloon glass
    d.ellipse([66, 48, 190, 174], fill=(248, 114, 32, 235), outline=INK, width=6)
    d.pieslice([66, 48, 190, 174], start=180, end=360, fill=(230, 242, 248, 85), outline=INK, width=6)
    draw_ice_cubes(d, [(96, 96, 26), (126, 104, 26)])
    d.ellipse([76, 44, 180, 62], outline=INK, width=5)
    d.line([(86, 84), (92, 144)], fill=GLASS_HI, width=7)


BUILDERS = {
    "aperol_spritz": draw_aperol_spritz,
    "beer": draw_beer_mug,
    "bloody_mary": lambda d: draw_highball(d, (214, 42, 34), (156, 22, 18), ice=True, celery=True,
                                           citrus=((238, 200, 44, 255), (255, 242, 146, 255))),
    "champagne": draw_champagne,
    "coke": lambda d: draw_highball(d, (96, 42, 18), (44, 18, 8), ice=True, bubbles=True,
                                    straw=(228, 48, 48, 255),
                                    citrus=((238, 200, 44, 255), (255, 242, 146, 255))),
    "cosmo": lambda d: draw_martini(d, (232, 66, 126, 240), garnish="lime"),
    "daiquiri": lambda d: draw_martini(d, (238, 242, 196, 235), garnish="lime", coupe=True),
    "g_and_t": lambda d: draw_highball(d, (212, 240, 246), (168, 220, 234), ice=True, bubbles=True,
                                       citrus=((56, 152, 58, 255), (170, 232, 108, 255))),
    "long_island": lambda d: draw_highball(d, (168, 86, 30), (96, 44, 16), ice=True,
                                           straw=(242, 184, 52, 255),
                                           citrus=((238, 200, 44, 255), (255, 242, 146, 255))),
    "mai_tai": lambda d: draw_rocks(d, (244, 144, 38), (192, 62, 28),
                                    citrus=((56, 152, 58, 255), (170, 232, 108, 255)), cherry=True),
    "margarita": lambda d: draw_martini(d, (176, 234, 96, 240), garnish="lime", salted=True, coupe=True),
    "mojito": lambda d: draw_highball(d, (206, 244, 198), (144, 218, 142), ice=True, bubbles=True,
                                      mint=True, straw=(62, 168, 78, 255),
                                      citrus=((56, 152, 58, 255), (170, 232, 108, 255))),
    "moscow_mule": draw_moscow_mule,
    "old_fash": lambda d: draw_rocks(d, (224, 118, 26), (154, 56, 14),
                                     citrus=((238, 128, 24, 255), (255, 178, 64, 255)), cherry=True),
    "pina_colada": draw_pina_colada,
    "rum_and_coke": lambda d: draw_highball(d, (112, 46, 20), (48, 18, 10), ice=True, bubbles=True,
                                            citrus=((56, 152, 58, 255), (170, 232, 108, 255))),
    "screwdriver": lambda d: draw_highball(d, (252, 182, 34), (236, 126, 18), ice=True,
                                           citrus=((238, 128, 24, 255), (255, 178, 64, 255))),
    "vodka_tonic": lambda d: draw_highball(d, (226, 244, 252), (186, 224, 244), ice=True, bubbles=True,
                                           citrus=((238, 200, 44, 255), (255, 242, 146, 255))),
    "whiskey_sour": lambda d: draw_rocks(d, (242, 194, 58), (210, 128, 22),
                                         citrus=((238, 200, 44, 255), (255, 242, 146, 255)), cherry=True),
}


def render_drink(name: str) -> Image.Image:
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(img, "RGBA")
    # Subtle warm coaster shadow at base
    d.ellipse([62, 210, 194, 238], fill=(18, 9, 6, 95))
    BUILDERS[name](d)
    return img.resize((OUT, OUT), Image.Resampling.LANCZOS)


def main():
    os.makedirs(DRINKS_DIR, exist_ok=True)
    names = sorted(BUILDERS.keys())
    cols = 16
    rows = (len(names) + cols - 1) // cols
    atlas = Image.new("RGBA", (cols * OUT, rows * OUT), (0, 0, 0, 0))
    regions = {}

    for idx, name in enumerate(names):
        icon = render_drink(name)
        icon.save(os.path.join(DRINKS_DIR, f"{name}.png"))
        x = (idx % cols) * OUT
        y = (idx // cols) * OUT
        atlas.alpha_composite(icon, (x, y))
        regions[name] = {"x": x, "y": y, "w": OUT, "h": OUT}

    atlas.save(ATLAS_PNG)
    with open(ATLAS_JSON, "w") as f:
        json.dump(
            {
                "texture": "drinks_atlas.png",
                "width": atlas.width,
                "height": atlas.height,
                "regions": regions,
            },
            f,
            indent=2,
        )
    print(f"Generated {len(names)} drinks -> {ATLAS_PNG} ({atlas.width}x{atlas.height})")


if __name__ == "__main__":
    main()
