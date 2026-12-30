#!/usr/bin/env python3
"""Çevre (ortam) modeli üretici: palmiye, el arabası, kil testi.

Prosedürel, düşük poligonlu GLB 2.0 dosyaları üretir (tek mesh, materyal başına primitive,
indekssiz değil: UNSIGNED_INT indeksli). Taban y=0'dadır; oyun modeli zemin üstüne (y=-0.5)
yerleştirir. Bu dosyalar yer tutucudur: Blender'da hazırlanan gerçek modeller AYNI ADLA
assets/models/env/ içine konursa oyun onları kullanır (kurallar için assets/README.md).

Kullanım: python3 tools/make_env_glb.py [çıktı_klasörü]
"""
import json
import math
import os
import struct
import sys

# ---- vektör yardımcıları ---------------------------------------------------
def add(a, b): return (a[0] + b[0], a[1] + b[1], a[2] + b[2])
def sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def mul(a, s): return (a[0] * s, a[1] * s, a[2] * s)
def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def norm(a):
    l = math.sqrt(dot(a, a)) or 1.0
    return (a[0] / l, a[1] / l, a[2] / l)

# ---- üçgen toplama ---------------------------------------------------------
class Model:
    def __init__(self):
        self.tris = {}  # materyal adı -> [(a, b, c, n)] (düz gölgeleme: her üçgenin normali)

    def tri(self, a, b, c, mat, n=None):
        if n is None:
            n = norm(cross(sub(b, a), sub(c, a)))
        self.tris.setdefault(mat, []).append((a, b, c, n))

    def tri_out(self, a, b, c, ref, mat):
        """Normali ref'ten dışa bakacak şekilde üçgen ekler."""
        n = norm(cross(sub(b, a), sub(c, a)))
        centroid = mul(add(add(a, b), c), 1.0 / 3.0)
        if dot(n, sub(centroid, ref)) < 0:
            b, c, n = c, b, mul(n, -1.0)
        self.tri(a, b, c, mat, n)

    def quad_out(self, a, b, c, d, ref, mat):
        self.tri_out(a, b, c, ref, mat)
        self.tri_out(a, c, d, ref, mat)

    def dtri(self, a, b, c, mat):
        """Her iki yüzü görünen üçgen (yaprak)."""
        n = norm(cross(sub(b, a), sub(c, a)))
        self.tri(a, b, c, mat, n)
        self.tri(a, c, b, mat, mul(n, -1.0))

    def box(self, c, h, mat):
        def P(sx, sy, sz):
            return (c[0] + sx * h[0], c[1] + sy * h[1], c[2] + sz * h[2])
        faces = [
            [(1, -1, -1), (1, 1, -1), (1, 1, 1), (1, -1, 1)],
            [(-1, -1, -1), (-1, -1, 1), (-1, 1, 1), (-1, 1, -1)],
            [(-1, 1, -1), (-1, 1, 1), (1, 1, 1), (1, 1, -1)],
            [(-1, -1, -1), (1, -1, -1), (1, -1, 1), (-1, -1, 1)],
            [(-1, -1, 1), (1, -1, 1), (1, 1, 1), (-1, 1, 1)],
            [(-1, -1, -1), (-1, 1, -1), (1, 1, -1), (1, -1, -1)],
        ]
        for f in faces:
            p = [P(*s) for s in f]
            self.quad_out(p[0], p[1], p[2], p[3], c, mat)

    def tube(self, p0, p1, r0, r1, seg, mat):
        """p0'dan p1'e uzanan yan yüzey (kesik koni / silindir). Uçlar kapatılır."""
        axis = norm(sub(p1, p0))
        helper = (0.0, 1.0, 0.0) if abs(axis[1]) < 0.9 else (1.0, 0.0, 0.0)
        u = norm(cross(axis, helper))
        v = cross(axis, u)
        mid = mul(add(p0, p1), 0.5)

        def ring(p, r, a):
            return add(p, mul(add(mul(u, math.cos(a)), mul(v, math.sin(a))), r))

        for k in range(seg):
            a0 = 2 * math.pi * k / seg
            a1 = 2 * math.pi * (k + 1) / seg
            self.quad_out(ring(p0, r0, a0), ring(p0, r0, a1), ring(p1, r1, a1), ring(p1, r1, a0), mid, mat)
            self.tri_out(p1, ring(p1, r1, a0), ring(p1, r1, a1), mid, mat)  # üst kapak
            self.tri_out(p0, ring(p0, r0, a1), ring(p0, r0, a0), mid, mat)  # alt kapak

# ---- modeller -------------------------------------------------------------
MATERIALS = {
    "trunk": ((0.50, 0.36, 0.20), 0.0, 0.90),
    "leaf": ((0.22, 0.42, 0.20), 0.0, 0.80),
    "wood": ((0.55, 0.37, 0.21), 0.0, 0.85),
    "iron": ((0.26, 0.26, 0.28), 0.8, 0.40),
    "clay": ((0.72, 0.42, 0.26), 0.0, 0.85),
}

def palm():
    m = Model()
    top = (0.0, 3.2, 0.0)
    m.tube((0.0, 0.0, 0.0), top, 0.18, 0.11, 8, "trunk")
    crown = top
    for k in range(7):
        a = 2 * math.pi * k / 7 + 0.3
        d = (math.cos(a), 0.0, math.sin(a))
        perp = (-math.sin(a), 0.0, math.cos(a))
        mid = add(add(crown, mul(d, 0.7)), (0.0, 0.15, 0.0))
        tip = add(add(crown, mul(d, 1.5)), (0.0, -0.55, 0.0))
        lm = add(mid, mul(perp, 0.22))
        rm = sub(mid, mul(perp, 0.22))
        m.dtri(crown, lm, rm, "leaf")
        m.dtri(lm, tip, rm, "leaf")
    return m

def cart():
    m = Model()
    m.box((0.0, 0.58, 0.0), (0.65, 0.07, 0.45), "wood")        # yatak
    m.box((0.0, 0.85, 0.42), (0.65, 0.22, 0.04), "wood")       # yan kenarlar
    m.box((0.0, 0.85, -0.42), (0.65, 0.22, 0.04), "wood")
    m.box((0.66, 0.85, 0.0), (0.04, 0.22, 0.42), "wood")       # arka kenar
    m.box((-0.66, 0.85, 0.0), (0.04, 0.22, 0.42), "wood")
    for z in (0.52, -0.52):                                     # tekerlekler (x ekseni)
        m.tube((-0.06, 0.32, z), (0.06, 0.32, z), 0.32, 0.32, 10, "iron")
    m.tube((-0.7, 0.58, 0.3), (-1.3, 0.85, 0.3), 0.03, 0.03, 4, "wood")  # sap
    m.tube((-0.7, 0.58, -0.3), (-1.3, 0.85, -0.3), 0.03, 0.03, 4, "wood")
    return m

def jar():
    m = Model()
    m.tube((0.0, 0.0, 0.0), (0.0, 0.45, 0.0), 0.30, 0.38, 10, "clay")  # gövde
    m.tube((0.0, 0.45, 0.0), (0.0, 0.80, 0.0), 0.38, 0.22, 10, "clay")  # omuz
    m.tube((0.0, 0.80, 0.0), (0.0, 0.95, 0.0), 0.22, 0.20, 10, "clay")  # boyun
    return m

MODELS = {"palm": palm, "cart": cart, "jar": jar}

# ---- GLB yazıcı -------------------------------------------------------------
def write_glb(model, path, name):
    buf = bytearray()
    views, accs, prims, mats = [], [], [], []
    mat_index = {}

    def view(data, target):
        while len(buf) % 4:
            buf.append(0)
        off = len(buf)
        buf.extend(data)
        views.append({"buffer": 0, "byteOffset": off, "byteLength": len(data), "target": target})
        return len(views) - 1

    def acc(v, count, ctype, typ, mn=None, mx=None):
        a = {"bufferView": v, "componentType": ctype, "count": count, "type": typ}
        if mn is not None:
            a["min"], a["max"] = mn, mx
        accs.append(a)
        return len(accs) - 1

    for mat_name, tris in model.tris.items():
        base, metal, rough = MATERIALS[mat_name]
        mats.append({"name": mat_name, "pbrMetallicRoughness": {
            "baseColorFactor": [base[0], base[1], base[2], 1.0],
            "metallicFactor": metal, "roughnessFactor": rough}})
        mat_index[mat_name] = len(mats) - 1

        # Her üçgenin üç köşesi ayrı tutulur (düz gölgeleme); indeksler 0..3N-1.
        pos, nrm = [], []
        for (a, b, c, n) in tris:
            for p in (a, b, c):
                pos.extend(p)
            nrm.extend(n + n + n)
        idx = list(range(len(pos) // 3))
        xs, ys, zs = pos[0::3], pos[1::3], pos[2::3]
        pa = acc(view(struct.pack("<%df" % len(pos), *pos), 34962), len(pos) // 3, 5126, "VEC3",
                 [min(xs), min(ys), min(zs)], [max(xs), max(ys), max(zs)])
        na = acc(view(struct.pack("<%df" % len(nrm), *nrm), 34962), len(nrm) // 3, 5126, "VEC3")
        ia = acc(view(struct.pack("<%dI" % len(idx), *idx), 34963), len(idx), 5125, "SCALAR")
        prims.append({"attributes": {"POSITION": pa, "NORMAL": na}, "indices": ia,
                      "material": mat_index[mat_name]})

    gltf = {
        "asset": {"version": "2.0", "generator": "urfa-kosusu make_env_glb.py"},
        "scene": 0,
        "scenes": [{"nodes": [0]}],
        "nodes": [{"name": name, "mesh": 0}],
        "meshes": [{"name": name, "primitives": prims}],
        "materials": mats,
        "accessors": accs,
        "bufferViews": views,
        "buffers": [{"byteLength": len(buf)}],
    }
    js = json.dumps(gltf, separators=(",", ":")).encode("utf-8")
    js += b" " * ((4 - len(js) % 4) % 4)
    while len(buf) % 4:
        buf.append(0)
    total = 12 + 8 + len(js) + 8 + len(buf)
    with open(path, "wb") as f:
        f.write(struct.pack("<III", 0x46546C67, 2, total))
        f.write(struct.pack("<II", len(js), 0x4E4F534A))
        f.write(js)
        f.write(struct.pack("<II", len(buf), 0x004E4942))
        f.write(bytes(buf))

def main():
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join("assets", "models", "env")
    os.makedirs(out, exist_ok=True)
    for name, build in MODELS.items():
        path = os.path.join(out, name + ".glb")
        write_glb(build(), path, name)
        print("yazildi:", path, os.path.getsize(path), "bayt")

if __name__ == "__main__":
    main()
