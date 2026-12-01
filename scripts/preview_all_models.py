#!/usr/bin/env python3
"""Render EVERY model in resources/config/models.json isolated in one studio contact sheet.

Supports .gltf (external or data-URI buffers, node transforms, PBR baseColor or texture),
.glb, and .obj (+ .mtl Kd / map_Kd). Outputs tests/e2e/all_models_isolated_contact.png.
"""

import base64
import io
import json
import math
import os
import re
import struct
import sys

from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RES = os.path.join(ROOT, "resources")
MODELS_JSON = os.path.join(RES, "config", "models.json")
TEXTURES = {}


def get_tex(path):
    if path not in TEXTURES:
        TEXTURES[path] = Image.open(path).convert("RGB")
    return TEXTURES[path]


def sample_tex(tex, u, v):
    u = u - math.floor(u)
    v = v - math.floor(v)
    tx = max(0, min(tex.width - 1, int(u * tex.width)))
    ty = max(0, min(tex.height - 1, int(v * tex.height)))
    return tex.getpixel((tx, ty))


def mat4_mul(a, b):
    out = [0.0] * 16
    for c in range(4):
        for r in range(4):
            out[c * 4 + r] = sum(a[k * 4 + r] * b[c * 4 + k] for k in range(4))
    return out


def mat4_from_trs(t=(0, 0, 0), r=(0, 0, 0, 1), s=(1, 1, 1)):
    x, y, z, w = r
    xx, yy, zz = x * x, y * y, z * z
    xy, xz, yz = x * y, x * z, y * z
    wx, wy, wz = w * x, w * y, w * z
    return [
        (1 - 2 * (yy + zz)) * s[0], (2 * (xy + wz)) * s[0], (2 * (xz - wy)) * s[0], 0.0,
        (2 * (xy - wz)) * s[1], (1 - 2 * (xx + zz)) * s[1], (2 * (yz + wx)) * s[1], 0.0,
        (2 * (xz + wy)) * s[2], (2 * (yz - wx)) * s[2], (1 - 2 * (xx + yy)) * s[2], 0.0,
        t[0], t[1], t[2], 1.0,
    ]


def xform_pt(m, p):
    return (
        m[0] * p[0] + m[4] * p[1] + m[8] * p[2] + m[12],
        m[1] * p[0] + m[5] * p[1] + m[9] * p[2] + m[13],
        m[2] * p[0] + m[6] * p[1] + m[10] * p[2] + m[14],
    )


def tri_normal(a, b, c):
    u = (b[0] - a[0], b[1] - a[1], b[2] - a[2])
    v = (c[0] - a[0], c[1] - a[1], c[2] - a[2])
    nx = u[1] * v[2] - u[2] * v[1]
    ny = u[2] * v[0] - u[0] * v[2]
    nz = u[0] * v[1] - u[1] * v[0]
    l = math.sqrt(nx * nx + ny * ny + nz * nz) or 1.0
    return (nx / l, ny / l, nz / l)


def load_gltf_or_glb(path):
    base = os.path.dirname(path)
    bin_chunk = None
    if path.endswith(".glb"):
        raw = open(path, "rb").read()
        pos = 12
        g = None
        while pos < len(raw):
            clen, ctype = struct.unpack_from("<II", raw, pos)
            pos += 8
            cdata = raw[pos : pos + clen]
            pos += clen
            if ctype == 0x4E4F534A:
                g = json.loads(cdata.decode("utf-8"))
            elif ctype == 0x004E4942:
                bin_chunk = cdata
    else:
        g = json.load(open(path))

    buffers = []
    for buf in g.get("buffers", []):
        uri = buf.get("uri")
        if uri is None:
            buffers.append(bin_chunk)
        elif uri.startswith("data:"):
            buffers.append(base64.b64decode(uri.split(",", 1)[1]))
        else:
            buffers.append(open(os.path.join(base, uri), "rb").read())

    def acc(i):
        a = g["accessors"][i]
        bv = g["bufferViews"][a["bufferView"]]
        n = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}[a["type"]]
        fmt = {5126: "f", 5123: "H", 5125: "I", 5121: "B", 5122: "h"}[a["componentType"]]
        size = struct.calcsize(fmt)
        off = bv.get("byteOffset", 0) + a.get("byteOffset", 0)
        stride = bv.get("byteStride", size * n)
        data = buffers[bv["buffer"]]
        return [struct.unpack_from("<" + fmt * n, data, off + k * stride)
                for k in range(a["count"])]

    def load_image(img_idx):
        key = (path, img_idx)
        if key in TEXTURES:
            return TEXTURES[key]
        im_def = g["images"][img_idx]
        if "uri" in im_def:
            uri = im_def["uri"]
            if uri.startswith("data:"):
                im = Image.open(io.BytesIO(base64.b64decode(uri.split(",", 1)[1]))).convert("RGB")
            else:
                im = Image.open(os.path.join(base, uri)).convert("RGB")
        else:
            bv = g["bufferViews"][im_def["bufferView"]]
            data = buffers[bv["buffer"]]
            off = bv.get("byteOffset", 0)
            im = Image.open(io.BytesIO(data[off : off + bv["byteLength"]])).convert("RGB")
        TEXTURES[key] = im
        return im

    # Walk scene graph for world transforms
    nodes = g.get("nodes", [])
    ident = [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1]
    mesh_xforms = []

    def visit(ni, parent_m):
        nd = nodes[ni]
        if "matrix" in nd:
            local = nd["matrix"]
        else:
            local = mat4_from_trs(
                nd.get("translation", (0, 0, 0)),
                nd.get("rotation", (0, 0, 0, 1)),
                nd.get("scale", (1, 1, 1)),
            )
        world = mat4_mul(parent_m, local)
        if "mesh" in nd:
            mesh_xforms.append((nd["mesh"], world))
        for ch in nd.get("children", []):
            visit(ch, world)

    if nodes:
        scenes = g.get("scenes", [])
        roots = scenes[g.get("scene", 0)].get("nodes", []) if scenes else list(range(len(nodes)))
        for r in roots:
            visit(r, ident)
    else:
        for mi in range(len(g.get("meshes", []))):
            mesh_xforms.append((mi, ident))

    tris = []
    mats = g.get("materials", [])
    texs = g.get("textures", [])
    for mi, world in mesh_xforms:
        for prim in g["meshes"][mi]["primitives"]:
            if "POSITION" not in prim["attributes"]:
                continue
            P = [xform_pt(world, p) for p in acc(prim["attributes"]["POSITION"])]
            T = acc(prim["attributes"]["TEXCOORD_0"]) if "TEXCOORD_0" in prim["attributes"] else None
            if "indices" in prim:
                idx = [i[0] for i in acc(prim["indices"])]
            else:
                idx = list(range(len(P)))

            base_col = (185, 185, 190)
            tex = None
            if "material" in prim and prim["material"] < len(mats):
                pbr = mats[prim["material"]].get("pbrMetallicRoughness", {})
                if "baseColorFactor" in pbr:
                    f = pbr["baseColorFactor"]
                    base_col = (int(f[0] * 255), int(f[1] * 255), int(f[2] * 255))
                if "baseColorTexture" in pbr:
                    ti = pbr["baseColorTexture"]["index"]
                    if ti < len(texs) and "source" in texs[ti]:
                        try:
                            tex = load_image(texs[ti]["source"])
                        except Exception:
                            tex = None

            step = max(1, (len(idx) // 3) // 2500)  # cap ultra-high-poly chars
            for t in range(0, len(idx) - 2, 3 * step):
                a, b, c = idx[t], idx[t + 1], idx[t + 2]
                if tex is not None and T is not None:
                    u = (T[a][0] + T[b][0] + T[c][0]) / 3.0
                    v = (T[a][1] + T[b][1] + T[c][1]) / 3.0
                    col = sample_tex(tex, u, v)
                else:
                    col = base_col
                n = tri_normal(P[a], P[b], P[c])
                tris.append((P[a], P[b], P[c], n, col))
    return tris


def load_mtl(path):
    mats = {}
    cur = None
    base = os.path.dirname(path)
    if not os.path.exists(path):
        return mats
    for line in open(path, errors="ignore"):
        parts = line.strip().split()
        if not parts:
            continue
        if parts[0] == "newmtl" and len(parts) >= 2:
            cur = parts[1]
            mats[cur] = {"col": (185, 185, 190), "tex": None}
        elif parts[0] == "Kd" and cur and len(parts) >= 4:
            mats[cur]["col"] = tuple(int(max(0, min(1, float(x))) * 255) for x in parts[1:4])
        elif parts[0] == "map_Kd" and cur and len(parts) >= 2:
            tp = os.path.join(base, parts[-1])
            if os.path.exists(tp):
                try:
                    mats[cur]["tex"] = get_tex(tp)
                except Exception:
                    pass
    return mats


def load_obj(path):
    base = os.path.dirname(path)
    V, VT = [], []
    mats = {}
    cur_mat = {"col": (185, 185, 190), "tex": None}
    tris = []
    for line in open(path, errors="ignore"):
        parts = line.strip().split()
        if not parts:
            continue
        k = parts[0]
        if k == "mtllib" and len(parts) >= 2:
            mats.update(load_mtl(os.path.join(base, parts[1])))
        elif k == "usemtl" and len(parts) >= 2:
            cur_mat = mats.get(parts[1], {"col": (185, 185, 190), "tex": None})
        elif k == "v" and len(parts) >= 4:
            V.append((float(parts[1]), float(parts[2]), float(parts[3])))
        elif k == "vt" and len(parts) >= 3:
            VT.append((float(parts[1]), 1.0 - float(parts[2])))
        elif k == "f" and len(parts) >= 4:
            idxs = []
            for tok in parts[1:]:
                sp = tok.split("/")
                vi = int(sp[0])
                vi = vi - 1 if vi > 0 else len(V) + vi
                ti = None
                if len(sp) >= 2 and sp[1]:
                    ti = int(sp[1])
                    ti = ti - 1 if ti > 0 else len(VT) + ti
                idxs.append((vi, ti))
            for i in range(1, len(idxs) - 1):
                (a, ta), (b, tb), (c, tc) = idxs[0], idxs[i], idxs[i + 1]
                col = cur_mat["col"]
                if cur_mat["tex"] is not None and ta is not None and tb is not None and tc is not None:
                    u = (VT[ta][0] + VT[tb][0] + VT[tc][0]) / 3.0
                    v = (VT[ta][1] + VT[tb][1] + VT[tc][1]) / 3.0
                    col = sample_tex(cur_mat["tex"], u, v)
                n = tri_normal(V[a], V[b], V[c])
                tris.append((V[a], V[b], V[c], n, col))
    return tris


def render_tile(tris, size=180, yaw_deg=35.0, pitch_deg=26.0):
    img = Image.new("RGB", (size, size), (40, 44, 50))
    if not tris:
        return img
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

    rtris = []
    xs, ys = [], []
    ld = (0.45, 0.72, 0.53)
    for a, b, c, n, col in tris:
        ra, rb, rc = rot(a), rot(b), rot(c)
        e1 = (rb[0] - ra[0], rb[1] - ra[1])
        e2 = (rc[0] - ra[0], rc[1] - ra[1])
        area = e1[0] * e2[1] - e1[1] * e2[0]
        if abs(area) < 1e-12:
            continue
        rn = rot(n)
        if area < 0:
            rn = (-rn[0], -rn[1], -rn[2])
            rb, rc = rc, rb
        nl = math.sqrt(rn[0] ** 2 + rn[1] ** 2 + rn[2] ** 2) or 1.0
        rn = (rn[0] / nl, rn[1] / nl, rn[2] / nl)
        shade = 0.40 + 0.60 * max(0.0, rn[0] * ld[0] + rn[1] * ld[1] + rn[2] * ld[2])
        scol = tuple(min(255, int(ch * shade)) for ch in col)
        rtris.append((ra, rb, rc, scol))
        xs.extend((ra[0], rb[0], rc[0]))
        ys.extend((ra[1], rb[1], rc[1]))

    if not rtris:
        return img

    pad, top_pad, bot_pad = 14, 10, 26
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
        minx = max(0, int(math.floor(min(sa[0], sb[0], sc[0]))))
        maxx = min(size - 1, int(math.ceil(max(sa[0], sb[0], sc[0]))))
        miny = max(0, int(math.floor(min(sa[1], sb[1], sc[1]))))
        maxy = min(size - 1, int(math.ceil(max(sa[1], sb[1], sc[1]))))
        denom = (sb[1] - sc[1]) * (sa[0] - sc[0]) + (sc[0] - sb[0]) * (sa[1] - sc[1])
        if abs(denom) < 1e-8:
            continue
        inv_d = 1.0 / denom
        for py in range(miny, maxy + 1):
            row = py * size
            for px_i in range(minx, maxx + 1):
                w0 = ((sb[1] - sc[1]) * (px_i - sc[0]) + (sc[0] - sb[0]) * (py - sc[1])) * inv_d
                w1 = ((sc[1] - sa[1]) * (px_i - sc[0]) + (sa[0] - sc[0]) * (py - sc[1])) * inv_d
                w2 = 1.0 - w0 - w1
                if w0 >= -1e-4 and w1 >= -1e-4 and w2 >= -1e-4:
                    z = w0 * sa[2] + w1 * sb[2] + w2 * sc[2]
                    if z > zbuf[row + px_i]:
                        zbuf[row + px_i] = z
                        px[px_i, py] = scol
    return img


def main():
    raw = re.sub(r"//.*", "", open(MODELS_JSON).read())
    models = json.loads(raw)["models"]
    # Skip characters / walls / floors if desired? Keep EVERYTHING in models.json!
    entries = []
    seen = set()
    for m in models:
        name = m["library_name"]
        if name in seen:
            continue
        seen.add(name)
        fpath = os.path.join(RES, m["folder"], m["filename"])
        if os.path.exists(fpath):
            entries.append((name, fpath))

    entries.sort(key=lambda x: x[0])
    cols = 10
    rows = (len(entries) + cols - 1) // cols
    tile = 180
    gap = 4
    sheet = Image.new("RGB", (cols * tile + (cols + 1) * gap,
                              rows * tile + (rows + 1) * gap), (24, 26, 30))
    draw = ImageDraw.Draw(sheet)

    cache = {}
    for i, (name, fpath) in enumerate(entries):
        if fpath not in cache:
            try:
                if fpath.endswith((".gltf", ".glb")):
                    cache[fpath] = load_gltf_or_glb(fpath)
                elif fpath.endswith(".obj"):
                    cache[fpath] = load_obj(fpath)
                else:
                    cache[fpath] = []
            except Exception as e:
                print(f"warn: {name} ({fpath}): {e}")
                cache[fpath] = []
        im = render_tile(cache[fpath], size=tile)
        x = gap + (i % cols) * (tile + gap)
        y = gap + (i // cols) * (tile + gap)
        sheet.paste(im, (x, y))
        draw.rectangle([x, y + tile - 20, x + tile, y + tile], fill=(28, 30, 36))
        draw.text((x + 6, y + tile - 16), name[:24], fill=(230, 232, 238))

    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(
        ROOT, "tests", "e2e", "all_models_isolated_contact.png")
    sheet.save(out)
    print(f"wrote {out} ({len(entries)} isolated models, {sheet.width}x{sheet.height})")


if __name__ == "__main__":
    main()
