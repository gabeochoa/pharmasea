"""Shared helpers for pharmasea's generated models.

Mirrors cartographer's scripts/valley_models/common.py, adapted to
pharmasea: tile units (1 unit = 1 tile, base at y = 0, centred on
x/z, front facing +z), one shared palette texture, flat shading.
Pure Python plus Pillow. Each model is one mesh / one primitive /
one material; colour comes from the palette UV, so no per-part
materials are needed.

A model module defines build() and returns write_model()'s report.
See make_generated_models.py for the registry and rebuild command.
"""

import json
import math
import os
import random
import struct

from PIL import Image

ROOT = os.path.dirname(
    os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, "resources", "models", "generated")
GENERATOR = "pharmasea make_generated_models.py"

PALETTE_NAME = "generated_palette"
# 8 x 8 swatches; the palette png bakes a vertical gradient into each
# cell (light at the top of a part, dark at the bottom) and palette_uv
# picks the point on that gradient, cartographer-style.
PALETTE = [
    ["wood_dark", (96, 66, 44)], ["wood", (150, 102, 62)],
    ["wood_light", (196, 152, 96)], ["plank", (176, 128, 82)],
    ["cut_wood", (226, 186, 128)], ["bark", (78, 56, 40)],
    ["metal_dark", (52, 52, 56)], ["iron", (84, 84, 90)],
    ["steel", (150, 154, 158)], ["chrome", (205, 210, 214)],
    ["brass", (188, 152, 66)], ["gold", (216, 178, 80)],
    ["red", (176, 52, 44)], ["red_dark", (128, 38, 34)],
    ["green", (58, 128, 66)], ["green_dark", (36, 90, 48)],
    ["blue", (58, 104, 172)], ["blue_dark", (40, 72, 126)],
    ["yellow", (224, 178, 62)], ["orange", (206, 110, 44)],
    ["cream", (238, 230, 208)], ["white", (244, 244, 240)],
    ["paper", (250, 248, 240)], ["black", (36, 34, 32)],
    ["rubber", (44, 44, 46)], ["glass", (150, 188, 200)],
    ["glass_dark", (70, 96, 110)], ["screen", (46, 64, 78)],
    ["screen_glow", (120, 220, 200)], ["lamp_glow", (255, 222, 150)],
    ["purple", (128, 84, 160)], ["pink", (232, 150, 166)],
    ["sick_green", (158, 168, 62)], ["sick_yellow", (206, 196, 86)],
    ["vomit", (172, 158, 58)], ["bucket", (168, 172, 176)],
    ["cloth_red", (178, 62, 54)], ["cloth_blue", (62, 96, 158)],
    ["cloth_cream", (232, 220, 186)], ["straw", (214, 190, 132)],
    ["leather", (122, 78, 48)], ["stone", (142, 140, 134)],
    ["concrete", (168, 166, 160)], ["neon_red", (240, 70, 70)],
    ["neon_blue", (80, 140, 240)], ["neon_green", (90, 220, 110)],
    ["neon_yellow", (250, 225, 90)], ["magenta", (210, 90, 190)],
    ["cyan", (90, 200, 215)], ["teal", (40, 130, 128)],
    ["maroon", (120, 48, 52)], ["olive", (128, 128, 72)],
    ["tan", (196, 164, 120)], ["grey", (128, 128, 128)],
    ["grey_light", (190, 190, 188)], ["grey_dark", (70, 70, 72)],
    ["copper", (184, 108, 66)], ["pewter", (120, 124, 128)],
    ["ivory", (240, 236, 222)], ["charcoal", (52, 52, 54)],
    ["emerald", (40, 150, 100)], ["sapphire", (50, 80, 180)],
    ["ruby", (190, 50, 60)], ["amber", (230, 160, 50)],
]
PAL_COLS = 8
PAL_ROWS = 8
PAL_CELL = 32
COLOR_INDEX = {name: i for i, (name, _) in enumerate(PALETTE)}


def write_palette(path):
    img = Image.new("RGBA", (PAL_COLS * PAL_CELL, PAL_ROWS * PAL_CELL),
                    (255, 0, 255, 255))
    px = img.load()
    for i, (_, rgb) in enumerate(PALETTE):
        cx = (i % PAL_COLS) * PAL_CELL
        cy = (i // PAL_COLS) * PAL_CELL
        for y in range(PAL_CELL):
            t = y / (PAL_CELL - 1)
            k = 1.14 - 0.42 * t
            c = tuple(max(0, min(255, int(ch * k))) for ch in rgb)
            for x in range(PAL_CELL):
                px[cx + x, cy + y] = c + (255,)
    img.save(path)


def palette_uv(color, t):
    i = COLOR_INDEX[color]
    u = ((i % PAL_COLS) + 0.5) / PAL_COLS
    v = ((i // PAL_COLS) + 0.1 + 0.8 * (1.0 - t)) / PAL_ROWS
    return u, v


# --- vector helpers -------------------------------------------------------

def sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def add(a, b):
    return (a[0] + b[0], a[1] + b[1], a[2] + b[2])


def mul(a, s):
    return (a[0] * s, a[1] * s, a[2] * s)


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2],
            a[0] * b[1] - a[1] * b[0])


def norm(a):
    length = math.sqrt(dot(a, a))
    if length < 1e-12:
        return (0.0, 1.0, 0.0)
    return (a[0] / length, a[1] / length, a[2] / length)


def poly_normal(pts):
    n = (0.0, 0.0, 0.0)
    for i in range(len(pts)):
        a = pts[i]
        b = pts[(i + 1) % len(pts)]
        n = add(n, ((a[1] - b[1]) * (a[2] + b[2]),
                    (a[2] - b[2]) * (a[0] + b[0]),
                    (a[0] - b[0]) * (a[1] + b[1])))
    return n


def centroid(pts):
    s = (0.0, 0.0, 0.0)
    for p in pts:
        s = add(s, p)
    return mul(s, 1.0 / len(pts))


def xform(polys, fn):
    return [[fn(p) for p in poly] for poly in polys]


def rot_y(polys, deg, about=(0.0, 0.0, 0.0)):
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)

    def f(p):
        x, z = p[0] - about[0], p[2] - about[2]
        return (about[0] + x * c + z * s, p[1],
                about[2] - x * s + z * c)
    return xform(polys, f)


def rot_x(polys, deg, about=(0.0, 0.0, 0.0)):
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)

    def f(p):
        y, z = p[1] - about[1], p[2] - about[2]
        return (p[0], about[1] + y * c - z * s,
                about[2] + y * s + z * c)
    return xform(polys, f)


def rot_z(polys, deg, about=(0.0, 0.0, 0.0)):
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)

    def f(p):
        x, y = p[0] - about[0], p[1] - about[1]
        return (about[0] + x * c - y * s, about[1] + x * s + y * c, p[2])
    return xform(polys, f)


def move(polys, d):
    return xform(polys, lambda p: add(p, d))


def scale(polys, s):
    return xform(polys, lambda p: (p[0] * s[0], p[1] * s[1], p[2] * s[2]))


# --- primitives (lists of polygons; front facing +z convention) ----------

def box(x0, y0, z0, x1, y1, z1, bottom=True):
    faces = [
        [(x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)],
        [(x1, y0, z0), (x0, y0, z0), (x0, y1, z0), (x1, y1, z0)],
        [(x1, y0, z1), (x1, y0, z0), (x1, y1, z0), (x1, y1, z1)],
        [(x0, y0, z0), (x0, y0, z1), (x0, y1, z1), (x0, y1, z0)],
        [(x0, y1, z1), (x1, y1, z1), (x1, y1, z0), (x0, y1, z0)],
    ]
    if bottom:
        faces.append([(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1)])
    return faces


def cbox(cx, y0, cz, sx, sy, sz, bottom=True):
    return box(cx - sx / 2, y0, cz - sz / 2, cx + sx / 2, y0 + sy,
               cz + sz / 2, bottom)


def ring(r, n, y, phase=0.0, rx=None, rz=None):
    rx = r if rx is None else rx
    rz = r if rz is None else rz
    return [(math.cos(phase + 2 * math.pi * i / n) * rx, y,
             math.sin(phase + 2 * math.pi * i / n) * rz) for i in range(n)]


def frustum(y0, y1, r0, r1, n, phase=0.0, bottom=True, top=True):
    a = ring(r0, n, y0, phase)
    faces = []
    if r1 <= 1e-6:
        tip = (0.0, y1, 0.0)
        for i in range(n):
            faces.append([a[i], a[(i + 1) % n], tip])
    else:
        b = ring(r1, n, y1, phase)
        for i in range(n):
            j = (i + 1) % n
            faces.append([a[i], a[j], b[j], b[i]])
        if top:
            faces.append(list(b))
    if bottom:
        faces.append(list(reversed(a)))
    return faces


def basis(d):
    d = norm(d)
    ref = (0.0, 1.0, 0.0) if abs(d[1]) < 0.9 else (1.0, 0.0, 0.0)
    u = norm(cross(ref, d))
    v = cross(d, u)
    return u, d, v


def orient(polys, p0, p1):
    u, d, v = basis(sub(p1, p0))
    return xform(polys, lambda p: add(p0, add(mul(u, p[0]),
                                              add(mul(d, p[1]), mul(v, p[2])))))


def cyl(p0, p1, r0, r1=None, n=8, phase=0.0, caps=True):
    if r1 is None:
        r1 = r0
    # Clamp excessive radial segments to keep a clean low-poly silhouette
    # (smooth-group vertex normals make 6-8 sided cylinders read silky smooth).
    n = min(n, 8)
    length = math.sqrt(dot(sub(p1, p0), sub(p1, p0)))
    return orient(frustum(0, length, r0, r1, n, phase, caps, caps), p0, p1)


def extrude_z(profile, z0, z1):
    """profile is (x, y) pairs, extruded along z."""
    front = [(x, y, z1) for x, y in profile]
    back = [(x, y, z0) for x, y in reversed(profile)]
    faces = [front, back]
    n = len(profile)
    for i in range(n):
        j = (i + 1) % n
        x0, y0 = profile[i]
        x1, y1 = profile[j]
        faces.append([(x0, y0, z0), (x1, y1, z0), (x1, y1, z1), (x0, y0, z1)])
    return faces


def extrude_x(profile, x0, x1):
    """profile is (z, y) pairs, extruded along x."""
    faces = extrude_z(profile, x0, x1)
    return xform(faces, lambda p: (p[2], p[1], p[0]))


def arc_profile(cx, cy, r, a0, a1, steps, close=True):
    """Points along an arc in the (x, y) plane, for extrude profiles."""
    pts = []
    for i in range(steps + 1):
        a = math.radians(a0 + (a1 - a0) * i / steps)
        pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return pts


def icosphere(subdiv):
    t = (1 + math.sqrt(5)) / 2
    verts = [norm(v) for v in [
        (-1, t, 0), (1, t, 0), (-1, -t, 0), (1, -t, 0), (0, -1, t),
        (0, 1, t), (0, -1, -t), (0, 1, -t), (t, 0, -1), (t, 0, 1),
        (-t, 0, -1), (-t, 0, 1)]]
    faces = [(0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11),
             (1, 5, 9), (5, 11, 4), (11, 10, 2), (10, 7, 6), (7, 1, 8),
             (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9),
             (4, 9, 5), (2, 4, 11), (6, 2, 10), (8, 6, 7), (9, 8, 1)]
    for _ in range(subdiv):
        cache = {}

        def mid(a, b):
            key = (min(a, b), max(a, b))
            if key not in cache:
                verts.append(norm(mul(add(verts[a], verts[b]), 0.5)))
                cache[key] = len(verts) - 1
            return cache[key]
        nf = []
        for a, b, c in faces:
            ab, bc, ca = mid(a, b), mid(b, c), mid(c, a)
            nf += [(a, ab, ca), (b, bc, ab), (c, ca, bc), (ab, bc, ca)]
        faces = nf
    return verts, faces


def blob(center, radii, seed=7, subdiv=1, jitter=0.18, squash_y=1.0):
    """A lumpy sphere. Deterministic: same seed, same blob."""
    rng = random.Random(seed)
    verts, faces = icosphere(subdiv)
    out = []
    for v in verts:
        k = 1.0 + rng.uniform(-jitter, jitter)
        out.append((center[0] + v[0] * radii[0] * k,
                    center[1] + v[1] * radii[1] * k * squash_y,
                    center[2] + v[2] * radii[2] * k))
    return [[out[a], out[b], out[c]] for a, b, c in faces]


def pyramid(cx, y0, cz, sx, sz, h):
    a = [(cx - sx / 2, y0, cz + sz / 2), (cx + sx / 2, y0, cz + sz / 2),
         (cx + sx / 2, y0, cz - sz / 2), (cx - sx / 2, y0, cz - sz / 2)]
    tip = (cx, y0 + h, cz)
    faces = [[a[i], a[(i + 1) % 4], tip] for i in range(4)]
    faces.append(list(reversed(a)))
    return faces


class Model:
    def __init__(self, name):
        self.name = name
        self.P = []
        self.N = []
        self.UV = []
        self.I = []

    def add(self, polys, color, grad=None, smooth_deg=55.0):
        polys = [self._dedupe(p) for p in polys]
        polys = [p for p in polys if len(p) >= 3]
        if not polys:
            return
        allp = [p for poly in polys for p in poly]
        if grad is None:
            ys = [p[1] for p in allp]
            grad = (min(ys), max(ys))
        g0, g1 = grad
        span = max(1e-6, g1 - g0)
        c = centroid(allp)

        # First pass: orient faces outward and collect face normals per vertex key
        oriented = []
        vert_normals = {}
        cos_thresh = math.cos(math.radians(smooth_deg))

        def vkey(p):
            return (round(p[0], 4), round(p[1], 4), round(p[2], 4))

        for poly in polys:
            n = poly_normal(poly)
            if dot(n, n) < 1e-16:
                continue
            if dot(n, sub(centroid(poly), c)) < 0:
                poly = list(reversed(poly))
                n = mul(n, -1)
            fn = norm(n)
            oriented.append((poly, fn))
            for p in poly:
                vert_normals.setdefault(vkey(p), []).append(fn)

        # Second pass: smooth-group vertex normals (average neighboring faces
        # meeting within smooth_deg so curved surfaces are silky smooth while
        # 90-degree box edges and cylinder end caps stay crisp).
        for poly, fn in oriented:
            base = len(self.P)
            for p in poly:
                sx, sy, sz = fn
                for other_n in vert_normals[vkey(p)]:
                    if dot(fn, other_n) >= cos_thresh:
                        sx += other_n[0]
                        sy += other_n[1]
                        sz += other_n[2]
                vn = norm((sx, sy, sz))
                t = max(0.0, min(1.0, (p[1] - g0) / span))
                self.P.append(p)
                self.N.append(vn)
                self.UV.append(palette_uv(color, t))
            for k in range(1, len(poly) - 1):
                self.I += [base, base + k, base + k + 1]

    @staticmethod
    def _dedupe(poly):
        out = []
        for p in poly:
            if not out or dot(sub(p, out[-1]), sub(p, out[-1])) > 1e-14:
                out.append(p)
        while len(out) > 1 and dot(sub(out[0], out[-1]),
                                   sub(out[0], out[-1])) < 1e-14:
            out.pop()
        return out

    def tris(self):
        return len(self.I) // 3

    def extents(self):
        xs = [p[0] for p in self.P]
        ys = [p[1] for p in self.P]
        zs = [p[2] for p in self.P]
        return (min(xs), max(xs), min(ys), max(ys), min(zs), max(zs))

    def ground(self):
        """Shift so min y is 0 and the x/z footprint is centred."""
        x0, x1, y0, _, z0, z1 = self.extents()
        dx = -(x0 + x1) / 2
        dz = -(z0 + z1) / 2
        dy = -y0
        self.P = [(p[0] + dx, p[1] + dy, p[2] + dz) for p in self.P]

    def write(self, out_dir):
        os.makedirs(out_dir, exist_ok=True)
        P, N, UV, I = self.P, self.N, self.UV, self.I
        big = len(P) > 65535
        pos = b"".join(struct.pack("<3f", *p) for p in P)
        uvb = b"".join(struct.pack("<2f", *t) for t in UV)
        nrm = b"".join(struct.pack("<3f", *n) for n in N)
        idx = struct.pack("<%d%s" % (len(I), "I" if big else "H"), *I)
        while len(idx) % 4:
            idx += b"\0"
        blobs = [pos, uvb, nrm, idx]
        views = []
        offset = 0
        for blob_bytes, target in zip(blobs, (34962, 34962, 34962, 34963)):
            views.append({"buffer": 0, "byteOffset": offset,
                          "byteLength": len(blob_bytes), "target": target})
            offset += len(blob_bytes)
        mins = [min(p[k] for p in P) for k in range(3)]
        maxs = [max(p[k] for p in P) for k in range(3)]
        accessors = [
            {"bufferView": 0, "componentType": 5126, "count": len(P),
             "type": "VEC3", "min": mins, "max": maxs},
            {"bufferView": 1, "componentType": 5126, "count": len(P),
             "type": "VEC2"},
            {"bufferView": 2, "componentType": 5126, "count": len(P),
             "type": "VEC3"},
            {"bufferView": 3, "componentType": 5125 if big else 5123,
             "count": len(I), "type": "SCALAR"},
        ]
        gltf = {
            "asset": {"generator": GENERATOR, "version": "2.0"},
            "scene": 0,
            "scenes": [{"name": "Scene", "nodes": [0]}],
            "nodes": [{"mesh": 0, "name": self.name}],
            "materials": [{"name": "generated", "pbrMetallicRoughness": {
                "baseColorTexture": {"index": 0}, "metallicFactor": 0,
                "roughnessFactor": 0.7}}],
            "meshes": [{"name": self.name, "primitives": [{
                "attributes": {"POSITION": 0, "TEXCOORD_0": 1,
                               "NORMAL": 2},
                "indices": 3, "material": 0}]}],
            "textures": [{"sampler": 0, "source": 0}],
            "images": [{"mimeType": "image/png",
                        "name": PALETTE_NAME, "uri": PALETTE_NAME + ".png"}],
            "samplers": [{"magFilter": 9728, "minFilter": 9728}],
            "accessors": accessors,
            "bufferViews": views,
            "buffers": [{"byteLength": offset,
                         "uri": self.name + ".bin"}],
        }
        with open(os.path.join(out_dir, self.name + ".bin"), "wb") as f:
            f.write(b"".join(blobs))
        with open(os.path.join(out_dir, self.name + ".gltf"), "w") as f:
            json.dump(gltf, f, indent=2)
            f.write("\n")


def write_model(m):
    """Ground a model and write it + the shared palette. Returns a
    report tuple (name, tris, extents) like cartographer's."""
    m.ground()
    write_palette(os.path.join(OUT, PALETTE_NAME + ".png"))
    m.write(OUT)
    x0, x1, y0, y1, z0, z1 = m.extents()
    return [(m.name, m.tris(), (x1 - x0, y1 - y0, z1 - z0))]


def print_report(report):
    for name, tris, size in report:
        print("%-24s %5d tris  %5.2f x %5.2f x %5.2f" %
              (name, tris, size[0], size[1], size[2]))
    print("wrote %d models to %s" % (len(report), os.path.relpath(OUT, ROOT)))


def run(build):
    print_report(build())
