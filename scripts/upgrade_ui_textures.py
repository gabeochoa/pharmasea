#!/usr/bin/env python3
"""
Procedurally upgrade Pharmasea's 6 leather pub-menu UI background textures
(resources/ui/*.png) while preserving exact SVG book bounds and icon positions.
"""

import math
import os
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

UI_DIR = os.path.join(os.path.dirname(__file__), "..", "resources", "ui")


def make_oak_table(w: int, h: int, seed: int = 42) -> Image.Image:
    """Warm dark oak bar-table planks with multi-octave wood grain and pub-lamp glow."""
    rng = np.random.default_rng(seed)
    y_grid, x_grid = np.mgrid[0:h, 0:w].astype(np.float32)

    # Horizontal planks (9 planks tall)
    plank_h = h / 9.0
    plank_idx = np.floor(y_grid / plank_h).astype(np.int32)
    plank_local_y = (y_grid % plank_h) / plank_h

    # Per-plank random offset and slight warm tint variation
    plank_offsets = rng.uniform(0, 500, size=12).astype(np.float32)
    plank_tints = rng.uniform(-0.07, 0.07, size=12).astype(np.float32)
    x_off = x_grid + plank_offsets[plank_idx]

    # Multi-frequency wood grain rings + wavy fibers
    warp = (
        6.0 * np.sin(x_off * 0.008 + plank_idx * 1.7)
        + 2.5 * np.sin(x_off * 0.023 + y_grid * 0.04)
    )
    grain_y = y_grid + warp
    grain = (
        0.55 * np.sin(grain_y * 0.32 + 0.8 * np.sin(x_off * 0.012))
        + 0.30 * np.sin(grain_y * 0.78 + x_off * 0.004)
        + 0.15 * np.sin(grain_y * 1.9 + plank_idx * 2.3)
    )
    # Fine horizontal wood fibers
    fiber = 0.08 * np.sin(y_grid * 2.7 + x_off * 0.015)

    # Base dark espresso oak color (#241108) modulated by grain & plank tint
    v = 0.5 + 0.22 * grain + fiber + plank_tints[plank_idx]
    v = np.clip(v, 0.15, 1.0)

    r = 26.0 + 38.0 * v
    g = 12.0 + 21.0 * v
    b = 6.0 + 11.0 * v

    # Plank seams (dark groove + subtle top highlight)
    seam_dist = np.minimum(plank_local_y, 1.0 - plank_local_y) * plank_h
    seam_dark = np.clip(seam_dist / 2.2, 0.25, 1.0)
    top_hi = np.where((plank_local_y * plank_h > 1.5) & (plank_local_y * plank_h < 3.5), 1.08, 1.0)
    r = r * seam_dark * top_hi
    g = g * seam_dark * top_hi
    b = b * seam_dark * top_hi

    # Subtle vertical plank butt joints staggered per row
    for row in range(10):
        joint_x = int(((row * 389 + 210) % (w - 160)) + 80)
        y0 = int(row * plank_h)
        y1 = min(h, int((row + 1) * plank_h))
        r[y0:y1, joint_x - 1 : joint_x + 1] *= 0.35
        g[y0:y1, joint_x - 1 : joint_x + 1] *= 0.35
        b[y0:y1, joint_x - 1 : joint_x + 1] *= 0.35

    # Warm overhead pub-lamp spotlight + cozy edge vignette
    cx, cy = w * 0.45, h * 0.44
    dist = np.sqrt(((x_grid - cx) / (w * 0.62)) ** 2 + ((y_grid - cy) / (h * 0.68)) ** 2)
    lamp = np.clip(1.22 - 0.52 * (dist ** 1.6), 0.55, 1.24)
    r = np.clip(r * lamp, 0, 255)
    g = np.clip(g * lamp * 0.98, 0, 255)
    b = np.clip(b * lamp * 0.94, 0, 255)

    rgb = np.stack([r, g, b], axis=-1).astype(np.uint8)
    return Image.fromarray(rgb, mode="RGB").convert("RGBA")


def make_leather_book(bw: int, bh: int, is_spread: bool) -> Image.Image:
    """Rich pebbled/quilted espresso-mahogany leather cover with gold stitching."""
    y_grid, x_grid = np.mgrid[0:bh, 0:bw].astype(np.float32)

    # Subtle diamond-tufted + pebbled leather micro-grain
    u = (x_grid + y_grid) * 0.24
    v = (x_grid - y_grid) * 0.24
    diamond = (np.abs(np.sin(u)) * np.abs(np.sin(v))) ** 0.7
    pebble = 0.5 + 0.5 * np.sin(x_grid * 0.95 + 0.5 * np.sin(y_grid * 0.7)) * np.cos(y_grid * 0.95)
    tex = 0.72 * diamond + 0.28 * pebble

    # Rich warm mahogany-plum leather (#442D30 -> #5B3C3D)
    r = 62.0 + 22.0 * tex
    g = 41.0 + 16.0 * tex
    b = 43.0 + 16.0 * tex

    # Soft pillowed edge shading (darker near outer edges, warm sheen in center)
    nx = (x_grid / bw) * 2.0 - 1.0
    ny = (y_grid / bh) * 2.0 - 1.0
    edge_shade = np.clip(1.06 - 0.22 * (nx ** 2 + ny ** 2), 0.72, 1.08)

    # Subtle top-left warm leather sheen
    sheen = np.exp(-(((nx + 0.35) ** 2 + (ny + 0.45) ** 2) / 0.85)) * 0.14
    mult = edge_shade + sheen

    if is_spread:
        # Realistic recessed book-spine crease down the center
        dx_mid = np.abs(x_grid - bw * 0.5)
        spine_shadow = 1.0 - 0.36 * np.exp(-((dx_mid / 24.0) ** 1.6))
        spine_hi = 1.0 + 0.06 * np.exp(-(((dx_mid - 26.0) / 14.0) ** 2))
        mult *= spine_shadow * spine_hi

    r = np.clip(r * mult, 0, 255)
    g = np.clip(g * mult, 0, 255)
    b = np.clip(b * mult, 0, 255)

    # Rounded-corner mask for leather cover
    rgb = np.stack([r, g, b], axis=-1).astype(np.uint8)
    book = Image.fromarray(rgb, mode="RGB").convert("RGBA")
    mask = Image.new("L", (bw, bh), 0)
    mdraw = ImageDraw.Draw(mask)
    mdraw.rounded_rectangle([0, 0, bw - 1, bh - 1], radius=14, fill=255)
    book.putalpha(mask)

    draw = ImageDraw.Draw(book, "RGBA")

    # Outer dark leather bevel + warm top-left rim highlight
    draw.rounded_rectangle([1, 1, bw - 2, bh - 2], radius=13, outline=(24, 13, 12, 230), width=3)
    draw.rounded_rectangle([4, 4, bw - 5, bh - 5], radius=11, outline=(112, 80, 74, 110), width=1)

    # Recessed blind-tooled groove + fine gold-thread saddle stitching
    inset = 18
    draw.rounded_rectangle(
        [inset - 2, inset - 2, bw - inset + 2, bh - inset + 2],
        radius=8,
        outline=(28, 16, 15, 165),
        width=2,
    )

    # Dashed gold saddle-stitching around perimeter
    stitch_col = (212, 180, 102, 145)
    dash, gap = 7, 5
    # Top & bottom
    for x in range(inset + 26, bw - inset - 26, dash + gap):
        draw.line([(x, inset), (min(x + dash, bw - inset - 26), inset)], fill=stitch_col, width=1)
        draw.line([(x, bh - inset), (min(x + dash, bw - inset - 26), bh - inset)], fill=stitch_col, width=1)
    # Left & right
    for y in range(inset + 26, bh - inset - 26, dash + gap):
        draw.line([(inset, y), (inset, min(y + dash, bh - inset - 26))], fill=stitch_col, width=1)
        draw.line([(bw - inset, y), (bw - inset, min(y + dash, bh - inset - 26))], fill=stitch_col, width=1)

    if is_spread:
        # Subtle spine stitching line
        cx = bw // 2
        draw.line([(cx, 10), (cx, bh - 10)], fill=(20, 10, 9, 175), width=2)
    else:
        # Embossed burnished-brass filigree divider below the title on Main Menu
        div_y = 136
        cx = bw // 2
        draw.line([(cx - 108, div_y + 1), (cx + 108, div_y + 1)], fill=(22, 12, 10, 170), width=2)
        draw.line([(cx - 108, div_y), (cx + 108, div_y)], fill=(224, 194, 110, 175), width=2)
        # Center brass diamond flourish
        pts = [(cx, div_y - 7), (cx + 9, div_y), (cx, div_y + 7), (cx - 9, div_y)]
        draw.polygon([(p[0], p[1] + 2) for p in pts], fill=(22, 12, 10, 160))
        draw.polygon(pts, fill=(232, 204, 116, 225), outline=(142, 108, 48, 255))
        # Flanking dots
        for dx in (-22, 22):
            draw.ellipse([cx + dx - 3, div_y - 3, cx + dx + 3, div_y + 3], fill=(224, 194, 110, 195))

        # Subtle embossed emblem medallion in the middle leather expanse
        my = 285
        r_outer, r_inner = 74, 62
        draw.ellipse([cx - r_outer, my - r_outer, cx + r_outer, my + r_outer], outline=(28, 16, 15, 130), width=3)
        draw.ellipse([cx - r_outer + 2, my - r_outer + 2, cx + r_outer - 2, my + r_outer - 2], outline=(218, 186, 104, 95), width=2)
        draw.ellipse([cx - r_inner, my - r_inner, cx + r_inner, my + r_inner], outline=(218, 186, 104, 65), width=1)
        # Stylized embossed tankard / pub goblet silhouette inside medallion
        # Cup body
        draw.rounded_rectangle([cx - 22, my - 24, cx + 16, my + 24], radius=5, fill=(44, 28, 28, 135), outline=(224, 194, 110, 125), width=2)
        # Foam crown
        for fx, fy, fr in [(-14, -26, 10), (-2, -30, 12), (10, -25, 9)]:
            draw.ellipse([cx + fx - fr, my + fy - fr, cx + fx + fr, my + fy + fr], fill=(224, 194, 110, 85), outline=(232, 204, 116, 120), width=1)
        # Mug handle
        draw.arc([cx + 10, my - 14, cx + 32, my + 14], start=-90, end=90, fill=(224, 194, 110, 130), width=4)
        # Vertical glass flutes
        for gx in (-12, -3, 6):
            draw.line([(cx + gx, my - 14), (cx + gx, my + 16)], fill=(224, 194, 110, 75), width=2)

    return book


def draw_brass_corner(canvas: Image.Image, x: int, y: int, corner: str, arm: int = 58, thick: int = 16):
    """Draw a 3D beveled burnished-brass L-bracket with metallic sheen and rivets."""
    # corner: 'tl', 'tr', 'bl', 'br'
    # Build in local space for 'tl' then flip as needed
    pad = 12
    sz = arm + pad * 2
    loc = Image.new("RGBA", (sz, sz), (0, 0, 0, 0))
    d = ImageDraw.Draw(loc, "RGBA")

    # Drop shadow
    sh = Image.new("RGBA", (sz, sz), (0, 0, 0, 0))
    sd = ImageDraw.Draw(sh, "RGBA")
    sd.rounded_rectangle([pad + 2, pad + 3, pad + arm + 2, pad + thick + 3], radius=4, fill=(10, 4, 2, 145))
    sd.rounded_rectangle([pad + 2, pad + 3, pad + thick + 2, pad + arm + 3], radius=4, fill=(10, 4, 2, 145))
    sh = sh.filter(ImageFilter.GaussianBlur(2.5))
    loc.alpha_composite(sh)

    # Base brass shape
    brass_base = (224, 192, 102, 255)
    brass_hi = (250, 232, 162, 255)
    brass_lo = (146, 112, 46, 255)
    brass_mid = (196, 160, 76, 255)

    d.rounded_rectangle([pad, pad, pad + arm, pad + thick], radius=4, fill=brass_base)
    d.rounded_rectangle([pad, pad, pad + thick, pad + arm], radius=4, fill=brass_base)

    # Metallic bevel: bright top/left edge, dark bottom/right edge
    d.line([(pad + 3, pad + 1), (pad + arm - 3, pad + 1)], fill=brass_hi, width=2)
    d.line([(pad + 1, pad + 3), (pad + 1, pad + arm - 3)], fill=brass_hi, width=2)
    d.line([(pad + thick, pad + thick - 1), (pad + arm - 2, pad + thick - 1)], fill=brass_lo, width=2)
    d.line([(pad + thick - 1, pad + thick), (pad + thick - 1, pad + arm - 2)], fill=brass_lo, width=2)
    d.line([(pad + arm - 1, pad + 3), (pad + arm - 1, pad + thick - 2)], fill=brass_lo, width=2)
    d.line([(pad + 3, pad + arm - 1), (pad + thick - 2, pad + arm - 1)], fill=brass_lo, width=2)

    # Inner recessed groove line
    d.line([(pad + 7, pad + 7), (pad + arm - 8, pad + 7)], fill=brass_mid, width=1)
    d.line([(pad + 7, pad + 7), (pad + 7, pad + arm - 8)], fill=brass_mid, width=1)

    # Three brass rivets
    for rx, ry in [(pad + 8, pad + 8), (pad + arm - 9, pad + 8), (pad + 8, pad + arm - 9)]:
        d.ellipse([rx - 3, ry - 3, rx + 3, ry + 3], fill=brass_lo)
        d.ellipse([rx - 2, ry - 2, rx + 2, ry + 2], fill=brass_hi)
        d.point((rx - 1, ry - 1), fill=(255, 248, 210, 255))

    if corner == "tr":
        loc = loc.transpose(Image.FLIP_LEFT_RIGHT)
        canvas.alpha_composite(loc, (x - arm - pad, y - pad))
    elif corner == "bl":
        loc = loc.transpose(Image.FLIP_TOP_BOTTOM)
        canvas.alpha_composite(loc, (x - pad, y - arm - pad))
    elif corner == "br":
        loc = loc.transpose(Image.FLIP_LEFT_RIGHT).transpose(Image.FLIP_TOP_BOTTOM)
        canvas.alpha_composite(loc, (x - arm - pad, y - arm - pad))
    else:
        canvas.alpha_composite(loc, (x - pad, y - pad))


def render_screen(filename: str, book_box: tuple[int, int, int, int], is_spread: bool, preserve_icons: bool = False):
    path = os.path.join(UI_DIR, filename)
    orig = Image.open(path).convert("RGBA")
    w, h = orig.size

    canvas = make_oak_table(w, h, seed=42)

    x0, y0, x1, y1 = book_box
    bw, bh = x1 - x0, y1 - y0

    # Deep warm cast shadow under the leather menu book
    shadow = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    sdraw = ImageDraw.Draw(shadow, "RGBA")
    sdraw.rounded_rectangle([x0 + 8, y0 + 12, x1 + 14, y1 + 18], radius=16, fill=(8, 3, 1, 185))
    shadow = shadow.filter(ImageFilter.GaussianBlur(12))
    canvas.alpha_composite(shadow)

    # Leather book cover
    book = make_leather_book(bw, bh, is_spread=is_spread)
    canvas.alpha_composite(book, (x0, y0))

    # 4 beveled burnished-brass corner brackets
    draw_brass_corner(canvas, x0 - 4, y0 - 4, "tl")
    draw_brass_corner(canvas, x1 + 4, y0 - 4, "tr")
    draw_brass_corner(canvas, x0 - 4, y1 + 4, "bl")
    draw_brass_corner(canvas, x1 + 4, y1 + 4, "br")

    if preserve_icons:
        # Preserve Discord & Itch icons at bottom-right from original main_menu.png
        # with warm parchment-cream tint and subtle drop shadow.
        arr = np.array(orig)
        icon_zone = arr[575:690, 995:1240].copy()
        # Original icons are bright white on dark wood
        lum = 0.299 * icon_zone[:, :, 0] + 0.587 * icon_zone[:, :, 1] + 0.114 * icon_zone[:, :, 2]
        alpha = np.clip((lum - 85.0) * (255.0 / 130.0), 0, 255).astype(np.uint8)
        icon_rgba = np.zeros_like(icon_zone)
        icon_rgba[:, :, 0] = 242
        icon_rgba[:, :, 1] = 230
        icon_rgba[:, :, 2] = 204
        icon_rgba[:, :, 3] = alpha
        icon_img = Image.fromarray(icon_rgba, mode="RGBA")
        # Drop shadow behind icons
        ish = Image.new("RGBA", icon_img.size, (12, 5, 2, 0))
        ish.putalpha(Image.fromarray((alpha.astype(np.float32) * 0.6).astype(np.uint8)))
        ish = ish.filter(ImageFilter.GaussianBlur(3))
        canvas.alpha_composite(ish, (995 + 2, 575 + 3))
        canvas.alpha_composite(icon_img, (995, 575))

    canvas.save(path)
    print(f"Upgraded {filename} ({w}x{h})")


def main():
    render_screen("main_menu.png", (156, 58, 520, 669), is_spread=False, preserve_icons=True)
    for name in [
        "about_screen.png",
        "username_screen.png",
        "network_selection_screen.png",
        "lobby_screen.png",
        "join_lobby_screen.png",
    ]:
        render_screen(name, (288, 61, 1012, 676), is_spread=True, preserve_icons=False)


if __name__ == "__main__":
    main()
