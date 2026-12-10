#!/usr/bin/env python3
"""Render a labeled 3/4 contact sheet of every model in resources/models/generated/.

    python3 scripts/preview_generated_models.py [OUT_PNG]

Pure Python plus Pillow (adapted from cartographer's preview_valley_models.py):
orthographic 3/4 view, backface-culled by winding (so inside-out faces show
as holes), z-buffer, Lambert shading. Writes tests/e2e/generated_models_contact.png
by default (gitignored).
"""

import glob
import json
import math
import os
import struct
import sys

from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GEN_DIR = os.path.join(ROOT, "resources", "models", "generated")
TEXTURES = {}


def load_gltf(path):
    g = json.load(open(path))
    base = os.path.dirname(path)
    data = open(os.path.join(base, g["buffers"][0]["uri"]), "rb").read()

    def acc(i):
        a = g["accessors"][i]
        bv = g["bufferViews"][a["bufferView"]]
        n = {"SCALAR": 1, "VEC2": 2, "VEC3": 3}[a["type"]]
        fmt = {5126: "f", 5123: "H", 5125: "I", 5121: "B"}[a["componentType"]]
        size = struct.calcsize(fmt)
        off = bv.get("byteOffset", 0) + a.get("byteOffset", 0)
        stride = bv.get("byteStride", size * n)
        return [struct.unpack_from("<" + fmt * n, data, off + k * stride)
                for k in range(a["count"])]

    img_path = os.path.join(base, g["images"][0]["uri"])
    if img_path not in TEXTURES:
        TEXTURES[img_path] = Image.open(img_path).convert("RGB")
    tex = TEXTURES[img_path]

    tris = []
    for mesh in g["meshes"]:
        for prim in mesh["primitives"]:
            P = acc(prim["attributes"]["POSITION"])
            N = acc(prim["attributes"]["NORMAL"])
            T = acc(prim["attributes"]["TEXCOORD_0"])
            idx = [i[0] for i in acc(prim["indices"])]
            for t in range(0, len(idx), 3):
                a, b, c = idx[t:t + 3]
                u = (T[a][0] + T[b][0] + T[c][0]) / 3.0
                v = (T[a][1] + T[b][1] + T[c][1]) / 3.0
                tx = max(0, min(tex.width - 1, int(u * tex.width)))
                ty = max(0, min(tex.height - 1, int(v * tex.height)))
                col = tex.getpixel((tx, ty))
                n = [(N[a][k] + N[b][k] + N[c][k]) / 3.0 for k in range(3)]
                tris.append((P[a], P[b], P[c], n, col))
    return tris


def render_tile(tris, size=240, yaw_deg=35.0, pitch_deg=26.0):
    img = Image.new("RGB", (size, size), (42, 46, 52))
    px = img.load()
    zbuf = [-1e9] * (size * size)

    cy, sy = math.cos(math.radians(yaw_deg)), math.sin(math.radians(yaw_deg))
    cp, sp = math.cos(math.radians(pitch_deg)), math.sin(math.radians(pitch_deg))

    def rot(p):
        x = p[0] * cy + p[2] * sy
        z = -p[0] * sy + p[2] * cy
        y = p[1] * cp - z * sp
        z2 = p[1] * sp + z * cp
        return (x, y, z2)

    # Project all vertices to compute tight framing.
    rtris = []
    xs, ys = [], []
    for a, b, c, n, col in tris:
        ra, rb, rc = rot(a), rot(b), rot(c)
        # Backface cull in view space (camera looks toward -z).
        e1 = (rb[0] - ra[0], rb[1] - ra[1])
        e2 = (rc[0] - ra[0], rc[1] - ra[1])
        if e1[0] * e2[1] - e1[1] * e2[0] <= 0:
            continue
        rn = rot(n)
        nl = math.sqrt(rn[0] ** 2 + rn[1] ** 2 + rn[2] ** 2) or 1.0
        rn = (rn[0] / nl, rn[1] / nl, rn[2] / nl)
        # Key light from upper-front-left + soft ambient.
        ld = (0.45, 0.72, 0.53)
        shade = 0.42 + 0.58 * max(0.0, rn[0] * ld[0] + rn[1] * ld[1] + rn[2] * ld[2])
        scol = tuple(min(255, int(ch * shade)) for ch in col)
        rtris.append((ra, rb, rc, scol))
        xs.extend((ra[0], rb[0], rc[0]))
        ys.extend((ra[1], rb[1], rc[1]))

    if not rtris:
        return img

    pad = 22
    top_pad = 14
    bot_pad = 34
    avail_w = size - 2 * pad
    avail_h = size - top_pad - bot_pad
    span_x = max(1e-5, max(xs) - min(xs))
    span_y = max(1e-5, max(ys) - min(ys))
    scale = min(avail_w / span_x, avail_h / span_y)
    cx = (min(xs) + max(xs)) * 0.5
    cy_mid = (min(ys) + max(ys)) * 0.5
    ox = size * 0.5
    oy = top_pad + avail_h * 0.5

    def to_scr(p):
        return (ox + (p[0] - cx) * scale, oy - (p[1] - cy_mid) * scale, p[2])

    for ra, rb, rc, scol in rtris:
        sa, sb, sc = to_scr(ra), to_scr(rb), to_scr(rc)
        x0 = max(0, int(math.floor(min(sa[0], sb[0], sc[0]))))
        x1 = min(size - 1, int(math.ceil(max(sa[0], sb[0], sc[0]))))
        y0 = max(0, int(math.floor(min(sa[1], sb[1], sc[1]))))
        y1 = min(size - 1, int(math.ceil(max(sa[1], sb[1], sc[1]))))
        denom = ((sb[1] - sc[1]) * (sa[0] - sc[0]) +
                 (sc[0] - sb[0]) * (sa[1] - sc[1]))
        if abs(denom) < 1e-9:
            continue
        inv_d = 1.0 / denom
        for py in range(y0, y1 + 1):
            for px_i in range(x0, x1 + 1):
                w1 = ((sb[1] - sc[1]) * (px_i + 0.5 - sc[0]) +
                      (sc[0] - sb[0]) * (py + 0.5 - sc[1])) * inv_d
                w2 = ((sc[1] - sa[1]) * (px_i + 0.5 - sc[0]) +
                      (sa[0] - sc[0]) * (py + 0.5 - sc[1])) * inv_d
                w3 = 1.0 - w1 - w2
                if w1 >= -1e-4 and w2 >= -1e-4 and w3 >= -1e-4:
                    z = w1 * sa[2] + w2 * sb[2] + w3 * sc[2]
                    k = py * size + px_i
                    if z > zbuf[k]:
                        zbuf[k] = z
                        px[px_i, py] = scol
    return img


def main():
    out_path = (sys.argv[1] if len(sys.argv) > 1
                else os.path.join(ROOT, "tests", "e2e",
                                  "generated_models_contact.png"))
    paths = sorted(glob.glob(os.path.join(GEN_DIR, "*.gltf")))
    if not paths:
        print("no .gltf files in", GEN_DIR)
        return 1

    tile = 240
    cols = 5
    rows = (len(paths) + cols - 1) // cols
    gap = 6
    sheet = Image.new("RGB", (cols * tile + (cols + 1) * gap,
                              rows * tile + (rows + 1) * gap), (24, 26, 30))
    draw = ImageDraw.Draw(sheet)

    for idx, p in enumerate(paths):
        name = os.path.splitext(os.path.basename(p))[0]
        tris = load_gltf(p)
        im = render_tile(tris, size=tile)
        r, c = divmod(idx, cols)
        x = gap + c * (tile + gap)
        y = gap + r * (tile + gap)
        sheet.paste(im, (x, y))
        draw.rectangle([x, y + tile - 24, x + tile, y + tile], fill=(24, 26, 30))
        draw.text((x + 8, y + tile - 19), name, fill=(235, 238, 242))

    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    sheet.save(out_path)
    print(f"wrote {out_path} ({len(paths)} models, {sheet.size[0]}x{sheet.size[1]})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
