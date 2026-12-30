#!/usr/bin/env python3
"""Urfa Koşusu - gerçek iskeletli oyuncu karakteri üretici (assets/models/runner.glb).

Urfa temalı erkek koşucu: şalvar, gömlek, yelek, kuşak, kefiye, çarık ayakkabı.
Yordam (prosedürel) olarak tek bir skinned mesh kurar: 21 eklemli iskelet,
yumuşatılmış deri ağırlıkları, 15 PBR materyal, 7 animasyon klibi.

Kurallar (bkz. assets/README.md):
  - glTF 2.0 Binary, Y-up, yalnızca TRS düğümler, LINEAR interpolasyon.
  - Karakter +Z yönüne bakar, ayaklar y=0'da, boy ~1.96 birim.
  - Klip adları: idle, run, jump, slide, swim, hit, fall.
  - Doku yok; yalnızca materyal sabitleri (baseColorFactor, metallic, roughness).

Kullanım: python3 tools/make_runner_glb.py [çıktı_yolu]
Varsayılan çıktı: assets/models/runner.glb
"""
import json
import math
import os
import struct
import sys

import numpy as np

# ---- iskelet ---------------------------------------------------------------
# (ad, ebeveyn, yerel öteleme). Tüm bağlama pozu dönüşleri birim (dünya eksenli).
BONES = [
    ("Hips",        None,         (0.0, 1.00, 0.0)),
    ("Spine",       "Hips",       (0.0, 0.12, 0.0)),
    ("Chest",       "Spine",      (0.0, 0.20, 0.0)),
    ("Neck",        "Chest",      (0.0, 0.26, 0.0)),
    ("Head",        "Neck",       (0.0, 0.07, 0.0)),
    ("ShoulderL",   "Chest",      (-0.070, 0.15, 0.0)),
    ("UpperArmL",   "ShoulderL",  (-0.155, 0.0, 0.0)),
    ("ForearmL",    "UpperArmL",  (0.0, -0.29, 0.0)),
    ("HandL",       "ForearmL",   (0.0, -0.25, 0.0)),
    ("ShoulderR",   "Chest",      (0.070, 0.15, 0.0)),
    ("UpperArmR",   "ShoulderR",  (0.155, 0.0, 0.0)),
    ("ForearmR",    "UpperArmR",  (0.0, -0.29, 0.0)),
    ("HandR",       "ForearmR",   (0.0, -0.25, 0.0)),
    ("ThighL",      "Hips",       (-0.105, -0.02, 0.0)),
    ("ShinL",       "ThighL",     (0.0, -0.44, 0.0)),
    ("FootL",       "ShinL",      (0.0, -0.44, 0.0)),
    ("ToeL",        "FootL",      (0.0, -0.06, 0.13)),
    ("ThighR",      "Hips",       (0.105, -0.02, 0.0)),
    ("ShinR",       "ThighR",     (0.0, -0.44, 0.0)),
    ("FootR",       "ShinR",      (0.0, -0.44, 0.0)),
    ("ToeR",        "FootR",      (0.0, -0.06, 0.13)),
]
BONE_INDEX = {b[0]: i for i, b in enumerate(BONES)}


def rest_world():
    """Bağlama pozunda her kemiğin dünya ötelemesi."""
    pos = {}
    for name, parent, local in BONES:
        p = pos[parent] if parent else np.zeros(3)
        pos[name] = p + np.array(local, dtype=float)
    return pos


REST = rest_world()

# ---- materyaller: (baseColorFactor, metallic, roughness) -------------------
MATERIALS = [
    ("Skin",        ((0.82, 0.62, 0.49, 1.0), 0.0, 0.62)),
    ("Hair",        ((0.10, 0.07, 0.055, 1.0), 0.0, 0.80)),
    ("EyeWhite",    ((0.94, 0.92, 0.89, 1.0), 0.0, 0.30)),
    ("Iris",        ((0.24, 0.15, 0.08, 1.0), 0.0, 0.35)),
    ("Shirt",       ((0.90, 0.86, 0.76, 1.0), 0.0, 0.85)),
    ("Vest",        ((0.44, 0.09, 0.08, 1.0), 0.0, 0.80)),
    ("Gold",        ((0.86, 0.66, 0.26, 1.0), 0.85, 0.35)),
    ("Sash",        ((0.70, 0.16, 0.11, 1.0), 0.0, 0.82)),
    ("Trousers",    ((0.19, 0.19, 0.22, 1.0), 0.0, 0.90)),
    ("Leather",     ((0.33, 0.18, 0.09, 1.0), 0.0, 0.55)),
    ("Sole",        ((0.09, 0.07, 0.06, 1.0), 0.0, 0.85)),
    ("Keffiyeh",    ((0.89, 0.84, 0.73, 1.0), 0.0, 0.90)),
    ("KeffiyehRed", ((0.63, 0.11, 0.10, 1.0), 0.0, 0.90)),
    ("Sock",        ((0.84, 0.80, 0.70, 1.0), 0.0, 0.88)),
    ("Lip",         ((0.63, 0.37, 0.33, 1.0), 0.0, 0.60)),
]
MAT_INDEX = {m[0]: i for i, m in enumerate(MATERIALS)}

# ---- deri ağırlığı yardımcıları --------------------------------------------
def smoothstep(a, b, x):
    t = np.clip((x - a) / (b - a), 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


def Y(V):
    return V[:, 1]


def X(V):
    return V[:, 0]


def Z(V):
    return V[:, 2]


def w_one(bone):
    def fn(V):
        return [(bone, np.ones(len(V)))]
    return fn


def w_torso(V):
    y = Y(V)
    s1 = smoothstep(1.06, 1.22, y)
    s2 = smoothstep(1.22, 1.40, y)
    s3 = smoothstep(1.52, 1.60, y)
    return [("Hips", 1.0 - s1), ("Spine", s1 * (1.0 - s2)), ("Chest", s2 * (1.0 - s3)), ("Neck", s3)]


def w_neck(V):
    s = smoothstep(1.57, 1.65, Y(V))
    return [("Neck", 1.0 - s), ("Head", s)]


def w_keffiyeh_drape(V):
    y = Y(V)
    sC = smoothstep(1.62, 1.42, y)
    sS = smoothstep(1.40, 1.26, y)
    return [("Head", 1.0 - sC), ("Chest", sC * (1.0 - sS)), ("Spine", sS * sC)]


def w_keffiyeh_tail(V):
    sS = smoothstep(1.46, 1.28, Y(V))
    return [("Chest", 1.0 - sS), ("Spine", sS)]


def w_hang(V):
    t = smoothstep(0.96, 0.80, Y(V))
    return [("Hips", 1.0 - 0.45 * t), ("ThighL", 0.45 * t)]


def w_deltoid(side):
    ua, sh = "UpperArm" + side, "Shoulder" + side
    def fn(V):
        top = smoothstep(1.40, 1.50, Y(V))
        return [(ua, 1.0 - 0.35 * top), (sh, 0.35 * top)]
    return fn


def w_upper_arm(side):
    ua, fa = "UpperArm" + side, "Forearm" + side
    def fn(V):
        t = smoothstep(1.27, 1.17, Y(V))
        return [(ua, 1.0 - t), (fa, t)]
    return fn


def w_forearm(side):
    fa, ha = "Forearm" + side, "Hand" + side
    def fn(V):
        h = smoothstep(0.99, 0.93, Y(V))
        return [(fa, 1.0 - h), (ha, h)]
    return fn


def w_palm(side):
    fa, ha = "Forearm" + side, "Hand" + side
    def fn(V):
        fy = smoothstep(0.93, 0.97, Y(V))
        return [(fa, fy), (ha, 1.0 - fy)]
    return fn


def w_thigh(side):
    th, sh, hp = "Thigh" + side, "Shin" + side, "Hips"
    def fn(V):
        y = Y(V)
        h = smoothstep(0.96, 1.05, y)
        kn = smoothstep(0.62, 0.52, y)
        return [(hp, h), (th, (1.0 - h) * (1.0 - kn)), (sh, (1.0 - h) * kn)]
    return fn


def w_shin(side):
    th, sh, ft = "Thigh" + side, "Shin" + side, "Foot" + side
    def fn(V):
        y = Y(V)
        ts = smoothstep(0.48, 0.60, y)
        ftw = smoothstep(0.17, 0.10, y)
        return [(th, ts), (sh, (1.0 - ts) * (1.0 - ftw)), (ft, ftw)]
    return fn


def w_sock(side):
    sh, ft = "Shin" + side, "Foot" + side
    def fn(V):
        ftw = smoothstep(0.17, 0.10, Y(V))
        return [(sh, 1.0 - ftw), (ft, ftw)]
    return fn


def w_shoe(side):
    ft, toe = "Foot" + side, "Toe" + side
    def fn(V):
        t = smoothstep(0.08, 0.15, Z(V))
        return [(ft, 1.0 - t), (toe, t)]
    return fn


# ---- geometri üreticileri --------------------------------------------------
def ring_xy(cx, cy, rx, ry, z, nseg, power):
    t = np.linspace(0.0, 2.0 * np.pi, nseg, endpoint=False)
    c, s = np.cos(t), np.sin(t)
    e = 2.0 / power
    u = np.sign(c) * np.abs(c) ** e
    v = np.sign(s) * np.abs(s) ** e
    return np.stack([cx + rx * u, cy + ry * v, np.full(nseg, z)], axis=1)


def ring_xz(cx, cz, rx, rz, y, nseg, power):
    t = np.linspace(0.0, 2.0 * np.pi, nseg, endpoint=False)
    c, s = np.cos(t), np.sin(t)
    e = 2.0 / power
    u = np.sign(c) * np.abs(c) ** e
    v = np.sign(s) * np.abs(s) ** e
    return np.stack([cx + rx * u, np.full(nseg, y), cz + rz * v], axis=1)


def _stitch(rings, cap_bottom, cap_top):
    """Halka listesinden (N x nseg x 3) kapalı tüp ağı kurar (yön sonra düzeltilir)."""
    rings = np.stack([np.asarray(r, dtype=float) for r in rings])
    nseg = rings[0].shape[0]
    nr = len(rings)
    V = rings.reshape(-1, 3)
    F = []
    for i in range(nr - 1):
        a = i * nseg
        b = (i + 1) * nseg
        for j in range(nseg):
            j2 = (j + 1) % nseg
            F.append((a + j, b + j, a + j2))
            F.append((a + j2, b + j, b + j2))
    V = list(V)
    if cap_bottom:
        c = rings[0].mean(axis=0)
        ci = len(V)
        V.append(c)
        for j in range(nseg):
            F.append((ci, j, (j + 1) % nseg))
    if cap_top:
        c = rings[-1].mean(axis=0)
        ci = len(V)
        V.append(c)
        a = (nr - 1) * nseg
        for j in range(nseg):
            F.append((ci, a + (j + 1) % nseg, a + j))
    return np.array(V, dtype=float), np.array(F, dtype=np.int32)


def loft_y(rings, nseg=12, cap_bottom=True, cap_top=True):
    """rings: (y, cx, cz, rx, rz, power)"""
    rr = [ring_xz(cx, cz, rx, rz, y, nseg, p) for (y, cx, cz, rx, rz, p) in rings]
    return _stitch(rr, cap_bottom, cap_top)


def loft_z(rings, nseg=12, cap_bottom=True, cap_top=True):
    """rings: (z, cx, cy, rx, ry, power)"""
    rr = [ring_xy(cx, cy, rx, ry, z, nseg, p) for (z, cx, cy, rx, ry, p) in rings]
    return _stitch(rr, cap_bottom, cap_top)


def ellipsoid(center, radii, nseg=10, nrings=5, power=2.0):
    cx, cy, cz = center
    rx, ry, rz = radii
    e = 2.0 / power
    rings = []
    for k in range(nrings + 1):
        u = -math.pi / 2 + math.pi * (k + 0.5) / (nrings + 1)
        su = math.copysign(abs(math.sin(u)) ** e, math.sin(u))
        cu = abs(math.cos(u)) ** e
        rings.append((cy + ry * su, cx, cz, max(rx * cu, 1e-4), max(rz * cu, 1e-4), power))
    return loft_y(rings, nseg, True, True)


class Builder:
    def __init__(self):
        self.parts = {}  # mat -> list of (V, F, J, W)

    def add(self, mat, geom, wfn):
        V, F = geom
        V = np.asarray(V, dtype=float)
        F = np.asarray(F, dtype=np.int32)
        # Kapalı parça yönünü işaretli hacimle düzelt (dışa bakan normaller).
        a, b, c = V[F[:, 0]], V[F[:, 1]], V[F[:, 2]]
        vol = np.sum(np.einsum("ij,ij->i", a, np.cross(b, c)))
        if vol < 0.0:
            F = F[:, [0, 2, 1]]
        J, W = weights_from_terms(V, wfn(V))
        self.parts.setdefault(mat, []).append((V, F, J, W))


def weights_from_terms(V, terms):
    N = len(V)
    J = np.zeros((N, 4), dtype=np.int32)
    W = np.zeros((N, 4), dtype=np.float32)
    for slot, (bone, w) in enumerate(terms[:4]):
        J[:, slot] = BONE_INDEX[bone]
        W[:, slot] = np.broadcast_to(np.asarray(w, dtype=float), (N,))
    tot = W.sum(axis=1, keepdims=True)
    tot[tot <= 1e-9] = 1.0
    W = W / tot
    # Ağırlığı sıfır olan yuvaları temizle (birinci ekleme işaret etsin).
    for s in range(4):
        zero = W[:, s] <= 0.0
        J[zero, s] = J[zero, 0]
    return J, W


def build_body():
    B = Builder()

    # ---- gövde: gömlek ------------------------------------------------------
    B.add("Shirt", loft_y([
        (0.99, 0, 0.015, .185, .128, 2.5),
        (1.06, 0, 0.015, .200, .140, 2.6),
        (1.16, 0, 0.015, .212, .150, 2.7),
        (1.28, 0, 0.012, .228, .155, 2.7),
        (1.38, 0, 0.008, .245, .158, 2.7),
        (1.47, 0, 0.000, .250, .150, 2.6),
        (1.53, 0, -0.004, .215, .135, 2.5),
        (1.57, 0, -0.006, .130, .105, 2.2),
        (1.60, 0, -0.004, .085, .085, 2.0),
    ], nseg=16), w_torso)

    # ---- yelek (koyu kırmızı) + altın işleme + düğmeler ---------------------
    B.add("Vest", loft_y([
        (1.12, 0, 0.016, .222, .157, 2.7),
        (1.22, 0, 0.015, .234, .163, 2.7),
        (1.34, 0, 0.010, .250, .168, 2.7),
        (1.44, 0, 0.004, .262, .166, 2.6),
        (1.50, 0, 0.000, .256, .156, 2.5),
        (1.54, 0, -0.004, .212, .138, 2.5),
    ], nseg=16), w_torso)
    for sx in (-1.0, 1.0):
        B.add("Gold", loft_y([
            (1.13, sx * .055, .165, .013, .008, 2.0),
            (1.24, sx * .055, .172, .013, .008, 2.0),
            (1.36, sx * .055, .181, .013, .008, 2.0),
            (1.46, sx * .055, .172, .013, .008, 2.0),
            (1.53, sx * .050, .148, .012, .008, 2.0),
        ], nseg=8), w_torso)
    for yb, zb in ((1.20, .177), (1.28, .182), (1.36, .184), (1.44, .175)):
        B.add("Gold", ellipsoid((0.0, yb, zb), (.015, .015, .010), nseg=8, nrings=2), w_torso)

    # ---- kuşak: kırmızı, altın şeritli, düğüm ve sarkan uç ------------------
    B.add("Sash", loft_y([
        (0.985, 0, 0.015, .215, .150, 2.7),
        (1.010, 0, 0.015, .224, .158, 2.7),
        (1.050, 0, 0.015, .226, .160, 2.7),
        (1.090, 0, 0.015, .226, .160, 2.7),
        (1.115, 0, 0.015, .220, .155, 2.7),
    ], nseg=16), w_torso)
    for ya, yb in ((1.028, 1.042), (1.066, 1.080)):
        B.add("Gold", loft_y([
            (ya, 0, 0.015, .231, .165, 2.7),
            (yb, 0, 0.015, .231, .165, 2.7),
        ], nseg=16), w_torso)
    B.add("Sash", ellipsoid((-0.10, 1.00, 0.160), (.050, .040, .036), nseg=10, nrings=3), w_one("Hips"))
    B.add("Sash", loft_y([
        (1.005, -0.115, 0.158, .045, .024, 3.0),
        (0.920, -0.135, 0.168, .048, .022, 3.0),
        (0.840, -0.155, 0.172, .050, .020, 3.0),
        (0.790, -0.165, 0.172, .048, .019, 3.0),
    ], nseg=10), w_hang)
    B.add("Gold", loft_y([
        (0.795, -0.165, 0.172, .047, .020, 3.0),
        (0.755, -0.172, 0.172, .038, .016, 3.0),
    ], nseg=10), w_hang)

    # ---- boyun --------------------------------------------------------------
    B.add("Skin", loft_y([
        (1.555, 0, -0.005, .072, .072, 2.0),
        (1.620, 0, -0.002, .066, .066, 2.0),
        (1.670, 0, 0.000, .068, .070, 2.0),
    ], nseg=12), w_neck)

    # ---- baş (yüz profili) --------------------------------------------------
    B.add("Skin", loft_y([
        (1.615, 0, -0.020, .040, .045, 2.2),
        (1.640, 0, 0.010, .075, .082, 2.2),
        (1.665, 0, 0.022, .090, .100, 2.2),
        (1.700, 0, 0.020, .100, .112, 2.2),
        (1.740, 0, 0.012, .110, .120, 2.2),
        (1.780, 0, 0.008, .113, .122, 2.2),
        (1.820, 0, 0.004, .110, .118, 2.2),
        (1.860, 0, 0.000, .100, .108, 2.2),
        (1.900, 0, -0.004, .082, .090, 2.2),
        (1.935, 0, -0.008, .050, .056, 2.2),
        (1.955, 0, -0.010, .016, .018, 2.2),
    ], nseg=16), w_one("Head"))

    # yüz ayrıntıları
    for sx in (-1.0, 1.0):
        B.add("EyeWhite", ellipsoid((sx * .045, 1.785, .117), (.026, .015, .018), nseg=12, nrings=3), w_one("Head"))
        B.add("Iris", ellipsoid((sx * .045, 1.785, .131), (.010, .010, .006), nseg=10, nrings=2), w_one("Head"))
        B.add("Skin", ellipsoid((sx * .046, 1.799, .124), (.030, .008, .014), nseg=10, nrings=2), w_one("Head"))
        B.add("Hair", ellipsoid((sx * .048, 1.814, .124), (.030, .0055, .008), nseg=10, nrings=2), w_one("Head"))
        B.add("Skin", ellipsoid((sx * .113, 1.760, .005), (.016, .034, .026), nseg=10, nrings=3), w_one("Head"))
        B.add("Hair", ellipsoid((sx * .104, 1.795, .040), (.012, .038, .030), nseg=8, nrings=3), w_one("Head"))
        # bıyık (Urfa erkeği): dışa ve aşağı kıvrılan üç parça
        B.add("Hair", ellipsoid((sx * .020, 1.695, .141), (.022, .010, .012), nseg=8, nrings=2), w_one("Head"))
        B.add("Hair", ellipsoid((sx * .045, 1.688, .132), (.024, .009, .011), nseg=8, nrings=2), w_one("Head"))
        B.add("Hair", ellipsoid((sx * .066, 1.676, .118), (.016, .008, .010), nseg=8, nrings=2), w_one("Head"))
    B.add("Skin", ellipsoid((0.0, 1.755, .130), (.020, .042, .026), nseg=10, nrings=3), w_one("Head"))
    B.add("Skin", ellipsoid((0.0, 1.720, .150), (.021, .019, .022), nseg=10, nrings=3), w_one("Head"))
    for sx in (-1.0, 1.0):
        B.add("Skin", ellipsoid((sx * .017, 1.713, .140), (.012, .011, .014), nseg=8, nrings=2), w_one("Head"))
    B.add("Lip", ellipsoid((0.0, 1.677, .116), (.030, .008, .010), nseg=10, nrings=2), w_one("Head"))

    # ---- kefiye: başlık, kırmızı kuşaklar, ön kıvrım, arka salım, omuz ucu ---
    B.add("Keffiyeh", loft_y([
        (1.845, 0, 0.004, .126, .136, 2.3),
        (1.865, 0, 0.002, .132, .140, 2.3),
        (1.893, 0, 0.000, .130, .136, 2.3),
        (1.925, 0, -0.004, .108, .114, 2.3),
        (1.955, 0, -0.008, .070, .076, 2.3),
        (1.975, 0, -0.010, .030, .032, 2.3),
        (1.984, 0, -0.010, .010, .010, 2.3),
    ], nseg=16), w_one("Head"))
    B.add("KeffiyehRed", loft_y([
        (1.878, 0, 0.002, .136, .144, 2.3),
        (1.893, 0, 0.000, .134, .140, 2.3),
    ], nseg=16), w_one("Head"))
    B.add("KeffiyehRed", loft_y([
        (1.935, 0, -0.006, .092, .098, 2.3),
        (1.947, 0, -0.008, .080, .086, 2.3),
    ], nseg=16), w_one("Head"))
    B.add("Keffiyeh", loft_y([
        (1.838, 0, 0.004, .130, .140, 2.3),
        (1.852, 0, 0.004, .138, .148, 2.3),
        (1.866, 0, 0.004, .134, .143, 2.3),
        (1.874, 0, 0.004, .126, .135, 2.3),
    ], nseg=16), w_one("Head"))
    # arkaya sarkan kefiye (düz, geniş)
    B.add("Keffiyeh", loft_y([
        (1.872, 0, -0.055, .118, .045, 4.0),
        (1.830, 0, -0.085, .132, .048, 4.0),
        (1.740, 0, -0.120, .146, .048, 4.0),
        (1.620, 0, -0.150, .160, .050, 4.0),
        (1.500, 0, -0.175, .172, .050, 4.0),
        (1.380, 0, -0.188, .176, .048, 4.0),
        (1.270, 0, -0.190, .164, .044, 4.0),
    ], nseg=14), w_keffiyeh_drape)
    for ya, za, rx, rz, yb, zb, ub in (
        (1.72, -0.128, .152, .054, 1.66, -0.140, .158),
        (1.50, -0.175, .178, .054, 1.44, -0.183, .181),
        (1.30, -0.190, .169, .048, 1.27, -0.190, .170),
    ):
        B.add("KeffiyehRed", loft_y([
            (ya, 0, za, rx, rz, 4.0),
            (yb, 0, zb, ub, rz, 4.0),
        ], nseg=14), w_keffiyeh_drape)
    # sol omuzdan öne sarkan uç
    B.add("Keffiyeh", loft_y([
        (1.500, -0.160, 0.100, .062, .028, 3.5),
        (1.420, -0.170, 0.125, .060, .028, 3.5),
        (1.320, -0.175, 0.135, .058, .026, 3.5),
        (1.240, -0.175, 0.138, .050, .024, 3.5),
    ], nseg=10), w_keffiyeh_tail)
    B.add("KeffiyehRed", loft_y([
        (1.305, -0.175, 0.135, .060, .028, 3.5),
        (1.275, -0.175, 0.136, .059, .027, 3.5),
    ], nseg=10), w_keffiyeh_tail)

    # ---- kollar (iki yan) ---------------------------------------------------
    for sx, side in ((-1.0, "L"), (1.0, "R")):
        cx = sx * 0.232
        B.add("Shirt", ellipsoid((sx * .238, 1.468, 0.0), (.085, .078, .092), nseg=12, nrings=4), w_deltoid(side))
        B.add("Shirt", loft_y([
            (1.500, cx, 0.000, .074, .080, 2.2),
            (1.440, cx, 0.000, .078, .082, 2.2),
            (1.360, cx, 0.002, .070, .074, 2.2),
            (1.280, cx, 0.002, .062, .066, 2.2),
            (1.235, cx, 0.002, .060, .064, 2.2),
        ], nseg=12), w_upper_arm(side))
        B.add("Shirt", loft_y([
            (1.235, cx, 0.002, .068, .072, 2.2),
            (1.255, cx, 0.002, .070, .073, 2.2),
            (1.272, cx, 0.002, .064, .068, 2.2),
        ], nseg=12), w_upper_arm(side))
        B.add("Skin", loft_y([
            (1.235, cx, 0.002, .050, .052, 2.2),
            (1.200, cx, 0.004, .062, .066, 2.2),
            (1.120, cx, 0.006, .066, .068, 2.2),
            (1.040, cx, 0.004, .054, .056, 2.2),
            (0.965, cx, 0.002, .044, .046, 2.2),
            (0.945, cx, 0.002, .040, .042, 2.2),
        ], nseg=12), w_forearm(side))
        B.add("Skin", loft_y([
            (0.955, cx, 0.004, .036, .026, 2.4),
            (0.920, cx, 0.008, .044, .030, 2.4),
            (0.890, cx, 0.010, .046, .030, 2.4),
            (0.872, cx, 0.010, .040, .028, 2.4),
        ], nseg=10), w_palm(side))
        for fx, fy in ((-.032, 0.838), (-.011, 0.826), (.011, 0.830), (.032, 0.840)):
            B.add("Skin", loft_y([
                (0.888, cx + fx, 0.012, .011, .012, 2.0),
                (0.860, cx + fx, 0.020, .0105, .011, 2.0),
                (fy, cx + fx, 0.020, .008, .008, 2.0),
            ], nseg=7), w_one("Hand" + side))
        B.add("Skin", loft_y([
            (0.915, cx - sx * .038, 0.022, .014, .014, 2.0),
            (0.890, cx - sx * .052, 0.040, .012, .012, 2.0),
            (0.868, cx - sx * .056, 0.050, .009, .009, 2.0),
        ], nseg=7), w_one("Hand" + side))

    # ---- kalça + bacaklar (şalvar) ------------------------------------------
    B.add("Trousers", loft_y([
        (0.855, 0, 0.005, .150, .120, 2.6),
        (0.900, 0, 0.008, .192, .140, 2.6),
        (0.970, 0, 0.012, .212, .150, 2.7),
        (1.030, 0, 0.014, .212, .148, 2.7),
        (1.060, 0, 0.012, .200, .140, 2.7),
    ], nseg=16), w_one("Hips"))
    for sx, side in ((-1.0, "L"), (1.0, "R")):
        lx = sx * 0.105
        B.add("Trousers", loft_y([
            (1.030, lx, 0.012, .108, .120, 2.4),
            (0.950, lx, 0.012, .114, .124, 2.4),
            (0.840, lx, 0.010, .112, .122, 2.4),
            (0.720, lx + sx * .004, 0.006, .102, .116, 2.4),
            (0.620, lx + sx * .006, 0.004, .094, .106, 2.4),
            (0.575, lx + sx * .006, 0.004, .094, .104, 2.4),
        ], nseg=12), w_thigh(side))
        B.add("Trousers", loft_y([
            (0.600, lx + sx * .006, 0.004, .098, .106, 2.4),
            (0.520, lx + sx * .010, 0.002, .102, .110, 2.4),
            (0.420, lx + sx * .014, 0.000, .106, .112, 2.5),
            (0.320, lx + sx * .016, 0.000, .106, .110, 2.5),
            (0.240, lx + sx * .014, 0.000, .098, .102, 2.5),
            (0.175, lx + sx * .010, 0.002, .070, .076, 2.4),
            (0.150, lx + sx * .006, 0.002, .052, .054, 2.3),
            (0.135, lx + sx * .004, 0.002, .048, .050, 2.3),
        ], nseg=12), w_shin(side))
        B.add("Sock", loft_y([
            (0.155, lx, 0.002, .046, .048, 2.2),
            (0.100, lx, 0.000, .044, .046, 2.2),
        ], nseg=12), w_sock(side))
        B.add("Leather", loft_y([
            (0.100, lx, 0.002, .056, .058, 2.2),
            (0.170, lx, 0.002, .060, .062, 2.2),
        ], nseg=12), w_sock(side))
        B.add("Leather", loft_z([
            (-0.092, lx, .058, .038, .046, 2.3),
            (-0.045, lx, .052, .050, .050, 2.3),
            (0.010, lx, .048, .054, .050, 2.3),
            (0.075, lx, .042, .052, .044, 2.3),
            (0.135, lx, .034, .044, .034, 2.3),
            (0.185, lx, .028, .028, .024, 2.3),
            (0.225, lx, .026, .010, .009, 2.2),
        ], nseg=12), w_shoe(side))
        B.add("Sole", loft_z([
            (-0.096, lx, .012, .040, .010, 2.6),
            (-0.045, lx, .011, .053, .011, 2.6),
            (0.010, lx, .011, .057, .011, 2.6),
            (0.075, lx, .011, .055, .011, 2.6),
            (0.135, lx, .012, .047, .010, 2.6),
            (0.190, lx, .014, .030, .008, 2.6),
            (0.228, lx, .016, .010, .005, 2.6),
        ], nseg=12), w_shoe(side))

    return B


# ---- animasyonlar ----------------------------------------------------------
def q_mul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return (
        aw * bx + ax * bw + ay * bz - az * by,
        aw * by - ax * bz + ay * bw + az * bx,
        aw * bz + ax * by - ay * bx + az * bw,
        aw * bw - ax * bx - ay * by - az * bz,
    )


def euler_quat(rx, ry, rz):
    """R = Rz * Ry * Rx (glTF: q = qz ⊗ qy ⊗ qx)."""
    hx, hy, hz = rx * 0.5, ry * 0.5, rz * 0.5
    qx = (math.sin(hx), 0.0, 0.0, math.cos(hx))
    qy = (0.0, math.sin(hy), 0.0, math.cos(hy))
    qz = (0.0, 0.0, math.sin(hz), math.cos(hz))
    q = q_mul(qz, q_mul(qy, qx))
    n = math.sqrt(sum(v * v for v in q))
    return tuple(v / n for v in q)


def _ss(a, b, x):
    t = max(0.0, min(1.0, (x - a) / (b - a)))
    return t * t * (3.0 - 2.0 * t)


def _clip_from_func(name, duration, nkeys, fn, loop=True):
    """fn(p) -> {kemik: (rx, ry, rz), 'HipsT': (dx, dy, dz)}; p 0..1."""
    keys = []
    for k in range(nkeys + 1):
        keys.append((duration * k / nkeys, fn(k / nkeys)))
    return _clip_from_keys(name, keys)


def _clip_from_keys(name, keys):
    bones = sorted({b for _, d in keys for b in d if b != "HipsT"})
    channels = []
    for b in bones:
        vals = []
        for _, d in keys:
            rx, ry, rz = d.get(b, (0.0, 0.0, 0.0))
            vals.append(euler_quat(rx, ry, rz))
        channels.append((b, 1, [t for t, _ in keys], vals))
    if any("HipsT" in d for _, d in keys):
        # glTF çeviri kanalı düğümün yerel çevirisini DEĞİŞTİRİR: dinlenme + fark.
        rest = np.array(dict((b[0], b[2]) for b in BONES)["Hips"], dtype=float)
        vals = [tuple(rest + np.array(d.get("HipsT", (0.0, 0.0, 0.0)), dtype=float)) for _, d in keys]
        channels.append(("Hips", 0, [t for t, _ in keys], vals))
    return {"name": name, "channels": channels, "duration": keys[-1][0]}


def anim_idle(p):
    a = 2.0 * math.pi * p
    br = math.sin(a)
    sw = math.cos(a)
    d = {
        "HipsT": (0.008 * sw, 0.010 * br, 0.0),
        "Hips": (0.0, 0.035 * sw, 0.012 * sw),
        "Spine": (0.015 * br, -0.030 * sw, -0.010 * sw),
        "Chest": (0.020 * br, -0.020 * sw, 0.0),
        "Neck": (-0.012 * br, 0.020 * sw, 0.0),
        "Head": (-0.010 * br, 0.030 * sw, 0.0),
        "UpperArmL": (0.020 * br, 0.0, -0.060 - 0.020 * br),
        "UpperArmR": (0.020 * br, 0.0, 0.060 + 0.020 * br),
        "ForearmL": (-0.120 - 0.020 * br, 0.0, 0.0),
        "ForearmR": (-0.120 - 0.020 * br, 0.0, 0.0),
        "HandL": (-0.050, 0.0, 0.0),
        "HandR": (-0.050, 0.0, 0.0),
    }
    return d


def _run_leg(phi):
    thigh = -0.78 * math.cos(phi) + 0.10
    rec = max(0.0, -math.sin(phi)) ** 1.15
    push = max(0.0, math.sin(phi)) ** 2
    shin = 0.12 + 1.15 * rec + 0.30 * push
    foot = 0.10 + 0.20 * max(0.0, -math.sin(phi)) - 0.10 * math.cos(phi)
    return thigh, shin, foot


def anim_run(p):
    a = 2.0 * math.pi * p
    tl, sl, fl = _run_leg(a)
    tr, sr, fr = _run_leg(a + math.pi)
    d = {
        "HipsT": (0.0, 0.025 * math.cos(2.0 * a) - 0.020, 0.0),
        "Hips": (0.06, 0.10 * math.cos(a), 0.03 * math.sin(a)),
        "Spine": (0.14, -0.14 * math.cos(a), 0.04 * math.sin(a)),
        "Chest": (0.10, -0.10 * math.cos(a), 0.0),
        "Neck": (-0.10, 0.05 * math.cos(a), 0.0),
        "Head": (-0.08, 0.07 * math.cos(a), 0.0),
        "ThighL": (tl, 0.0, 0.0), "ShinL": (sl, 0.0, 0.0), "FootL": (fl, 0.0, 0.0),
        "ThighR": (tr, 0.0, 0.0), "ShinR": (sr, 0.0, 0.0), "FootR": (fr, 0.0, 0.0),
        "UpperArmL": (0.80 * math.cos(a), 0.0, -0.10),
        "UpperArmR": (-0.80 * math.cos(a), 0.0, 0.10),
        "ForearmL": (-1.30 + 0.25 * math.cos(a), 0.0, 0.0),
        "ForearmR": (-1.30 - 0.25 * math.cos(a), 0.0, 0.0),
        "HandL": (-0.10, 0.0, 0.0), "HandR": (-0.10, 0.0, 0.0),
        "ToeL": (0.0, 0.0, 0.0), "ToeR": (0.0, 0.0, 0.0),
    }
    return d


def anim_jump(p):
    # 0.9 sn: hazırlık, itiş, havalanma, tepe, iniş, yumuşama
    keys = [
        (0.00, {"HipsT": (0, -0.06, 0), "Hips": (0.10, 0, 0), "Spine": (0.15, 0, 0), "Chest": (0.05, 0, 0),
                "Neck": (-0.10, 0, 0), "Head": (-0.05, 0, 0),
                "ThighL": (-0.35, 0, 0), "ShinL": (0.55, 0, 0), "FootL": (-0.20, 0, 0),
                "ThighR": (-0.35, 0, 0), "ShinR": (0.55, 0, 0), "FootR": (-0.20, 0, 0),
                "UpperArmL": (0.50, 0, -0.12), "UpperArmR": (0.50, 0, 0.12),
                "ForearmL": (-0.90, 0, 0), "ForearmR": (-0.90, 0, 0)}),
        (0.15, {"HipsT": (0, 0.04, 0), "Hips": (0.02, 0, 0), "Spine": (0.05, 0, 0), "Chest": (0.0, 0, 0),
                "Neck": (-0.05, 0, 0), "Head": (-0.05, 0, 0),
                "ThighL": (0.12, 0, 0), "ShinL": (0.10, 0, 0), "FootL": (0.35, 0, 0),
                "ThighR": (0.12, 0, 0), "ShinR": (0.10, 0, 0), "FootR": (0.35, 0, 0),
                "UpperArmL": (-2.20, 0, -0.15), "UpperArmR": (-2.20, 0, 0.15),
                "ForearmL": (-0.25, 0, 0), "ForearmR": (-0.25, 0, 0)}),
        (0.35, {"HipsT": (0, 0.02, 0), "Hips": (0.06, 0, 0), "Spine": (0.10, 0, 0), "Chest": (0.05, 0, 0),
                "Neck": (-0.10, 0, 0), "Head": (-0.05, 0, 0),
                "ThighL": (-1.00, 0, 0), "ShinL": (1.50, 0, 0), "FootL": (0.10, 0, 0),
                "ThighR": (-0.35, 0, 0), "ShinR": (0.75, 0, 0), "FootR": (0.25, 0, 0),
                "UpperArmL": (-1.90, 0, -0.25), "UpperArmR": (-1.50, 0, 0.25),
                "ForearmL": (-0.50, 0, 0), "ForearmR": (-0.50, 0, 0)}),
        (0.58, {"HipsT": (0, 0.0, 0), "Hips": (0.04, 0, 0), "Spine": (0.08, 0, 0), "Chest": (0.03, 0, 0),
                "Neck": (-0.06, 0, 0), "Head": (-0.04, 0, 0),
                "ThighL": (-0.50, 0, 0), "ShinL": (0.70, 0, 0), "FootL": (-0.05, 0, 0),
                "ThighR": (-0.25, 0, 0), "ShinR": (0.50, 0, 0), "FootR": (0.05, 0, 0),
                "UpperArmL": (-1.10, 0, -0.50), "UpperArmR": (-1.10, 0, 0.50),
                "ForearmL": (-0.40, 0, 0), "ForearmR": (-0.40, 0, 0)}),
        (0.78, {"HipsT": (0, -0.01, 0), "Hips": (0.10, 0, 0), "Spine": (0.12, 0, 0), "Chest": (0.04, 0, 0),
                "Neck": (-0.10, 0, 0), "Head": (-0.05, 0, 0),
                "ThighL": (-0.25, 0, 0), "ShinL": (0.30, 0, 0), "FootL": (-0.25, 0, 0),
                "ThighR": (-0.15, 0, 0), "ShinR": (0.25, 0, 0), "FootR": (-0.25, 0, 0),
                "UpperArmL": (-0.30, 0, -0.30), "UpperArmR": (-0.30, 0, 0.30),
                "ForearmL": (-0.50, 0, 0), "ForearmR": (-0.50, 0, 0)}),
        (0.90, {"HipsT": (0, -0.10, 0), "Hips": (0.12, 0, 0), "Spine": (0.28, 0, 0), "Chest": (0.10, 0, 0),
                "Neck": (-0.20, 0, 0), "Head": (-0.10, 0, 0),
                "ThighL": (-0.55, 0, 0), "ShinL": (0.85, 0, 0), "FootL": (-0.10, 0, 0),
                "ThighR": (-0.55, 0, 0), "ShinR": (0.85, 0, 0), "FootR": (-0.10, 0, 0),
                "UpperArmL": (0.30, 0, -0.15), "UpperArmR": (0.30, 0, 0.15),
                "ForearmL": (-0.70, 0, 0), "ForearmR": (-0.70, 0, 0)}),
    ]
    return _clip_from_keys("jump", keys)


def anim_slide(p):
    a = 2.0 * math.pi * p
    bob = 0.012 * math.sin(a)
    d = {
        "HipsT": (0.0, -0.58 + bob, -0.05),
        "Hips": (-0.35, 0.05 * math.sin(a), 0.04),
        "Spine": (0.15 + 0.02 * math.sin(a), 0.0, -0.03),
        "Chest": (0.10, 0.0, 0.0),
        "Neck": (-0.25, 0.0, 0.0),
        "Head": (-0.15, 0.04 * math.sin(a), 0.0),
        "ThighL": (-1.10, 0.0, 0.0), "ShinL": (0.15, 0.0, 0.0), "FootL": (-0.20, 0.0, 0.0),
        "ThighR": (-0.75, 0.0, -0.12), "ShinR": (2.35, 0.0, 0.0), "FootR": (0.40, 0.0, 0.0),
        "UpperArmL": (-0.95, 0.0, -0.20), "ForearmL": (-0.30, 0.0, 0.0), "HandL": (-0.10, 0.0, 0.0),
        "UpperArmR": (1.65, 0.0, 0.35), "ForearmR": (-0.15, 0.0, 0.0), "HandR": (0.10, 0.0, 0.0),
    }
    return d


def anim_swim(p):
    a = 2.0 * math.pi * p

    def stroke(ph):
        upper = -2.60 + 1.30 * math.sin(ph)
        fore = -0.35 + 0.50 * max(0.0, math.cos(ph))
        return upper, fore

    ul, fl = stroke(a)
    ur, fr = stroke(a + math.pi)
    flap = 2.0 * a
    d = {
        "HipsT": (0.0, 0.16 + 0.02 * math.sin(flap), 0.0),
        "Hips": (1.15, 0.06 * math.sin(a), 0.04 * math.sin(a)),
        "Spine": (-0.25, -0.05 * math.sin(a), 0.0),
        "Chest": (-0.10, 0.0, 0.0),
        "Neck": (-0.35, 0.0, 0.0),
        "Head": (-0.25, 0.0, 0.0),
        "ThighL": (-0.12 + 0.25 * math.sin(flap), 0.0, 0.0),
        "ThighR": (-0.12 - 0.25 * math.sin(flap), 0.0, 0.0),
        "ShinL": (0.15 + 0.25 * max(0.0, math.sin(flap + 0.6)), 0.0, 0.0),
        "ShinR": (0.15 + 0.25 * max(0.0, -math.sin(flap + 0.6)), 0.0, 0.0),
        "FootL": (0.35, 0.0, 0.0), "FootR": (0.35, 0.0, 0.0),
        "UpperArmL": (ul, 0.0, -0.35), "UpperArmR": (ur, 0.0, 0.35),
        "ForearmL": (fl, 0.0, 0.0), "ForearmR": (fr, 0.0, 0.0),
        "HandL": (-0.10, 0.0, 0.0), "HandR": (-0.10, 0.0, 0.0),
    }
    return d


def anim_hit(p):
    keys = [
        (0.00, {"HipsT": (0, 0.0, 0), "Hips": (0.04, 0, 0), "Spine": (0.15, 0, 0), "Chest": (0.08, 0, 0),
                "Neck": (-0.08, 0, 0), "Head": (-0.04, 0, 0),
                "ThighL": (-0.30, 0, 0), "ShinL": (0.35, 0, 0), "ThighR": (0.10, 0, 0), "ShinR": (0.25, 0, 0),
                "UpperArmL": (-0.30, 0, -0.12), "UpperArmR": (0.30, 0, 0.12),
                "ForearmL": (-1.0, 0, 0), "ForearmR": (-1.0, 0, 0)}),
        (0.08, {"HipsT": (0, -0.04, -0.06), "Hips": (-0.25, 0, 0), "Spine": (-0.25, 0, 0), "Chest": (-0.15, 0, 0),
                "Neck": (0.35, 0, 0), "Head": (0.20, 0, 0),
                "ThighL": (-0.35, 0, 0), "ShinL": (0.60, 0, 0), "ThighR": (0.25, 0, 0), "ShinR": (0.35, 0, 0),
                "UpperArmL": (-1.30, 0, -0.75), "UpperArmR": (-1.30, 0, 0.75),
                "ForearmL": (-0.75, 0, 0), "ForearmR": (-0.75, 0, 0)}),
        (0.20, {"HipsT": (0, -0.10, -0.04), "Hips": (-0.35, 0, 0), "Spine": (-0.30, 0, 0), "Chest": (-0.12, 0, 0),
                "Neck": (0.30, 0, 0), "Head": (0.15, 0, 0),
                "ThighL": (-0.55, 0, 0), "ShinL": (0.90, 0, 0), "ThighR": (0.10, 0, 0), "ShinR": (0.50, 0, 0),
                "UpperArmL": (-0.50, 0, -1.00), "UpperArmR": (-0.50, 0, 1.00),
                "ForearmL": (-0.50, 0, 0), "ForearmR": (-0.50, 0, 0)}),
        (0.45, {"HipsT": (0, -0.06, -0.03), "Hips": (-0.20, 0, 0), "Spine": (-0.10, 0, 0), "Chest": (-0.05, 0, 0),
                "Neck": (0.15, 0, 0), "Head": (0.10, 0, 0),
                "ThighL": (0.10, 0, 0), "ShinL": (0.40, 0, 0), "ThighR": (0.25, 0, 0), "ShinR": (0.30, 0, 0),
                "UpperArmL": (1.20, 0, -0.40), "UpperArmR": (1.20, 0, 0.40),
                "ForearmL": (-0.35, 0, 0), "ForearmR": (-0.35, 0, 0)}),
    ]
    return _clip_from_keys("hit", keys)


def anim_fall(p):
    a = 2.0 * math.pi * p

    def leg(ph, base_th, base_sh):
        return base_th + 0.25 * math.sin(ph), base_sh + 0.20 * math.sin(ph + 0.6)

    tl, sl = leg(a, 0.35, 0.55)
    tr, sr = leg(a + math.pi, 0.15, 0.35)
    d = {
        "HipsT": (0.0, 0.10 + 0.02 * math.sin(a), -0.04),
        "Hips": (-0.55 + 0.05 * math.sin(a), 0.04 * math.sin(a), 0.03 * math.sin(a)),
        "Spine": (-0.15, 0.0, 0.0),
        "Chest": (-0.10, 0.0, 0.0),
        "Neck": (0.25, 0.0, 0.0),
        "Head": (0.20, 0.04 * math.sin(a), 0.0),
        "ThighL": (tl, 0.0, 0.0), "ShinL": (sl, 0.0, 0.0), "FootL": (0.20, 0.0, 0.0),
        "ThighR": (tr, 0.0, 0.0), "ShinR": (sr, 0.0, 0.0), "FootR": (0.20, 0.0, 0.0),
        "UpperArmL": (2.50 + 0.18 * math.sin(a), 0.0, -0.30),
        "UpperArmR": (2.50 - 0.18 * math.sin(a), 0.0, 0.30),
        "ForearmL": (0.40 + 0.20 * math.sin(a + 0.5), 0.0, 0.0),
        "ForearmR": (0.40 - 0.20 * math.sin(a + 0.5), 0.0, 0.0),
        "HandL": (0.10, 0.0, 0.0), "HandR": (0.10, 0.0, 0.0),
    }
    return d


def build_clips():
    return [
        _clip_from_func("idle", 2.4, 8, anim_idle, loop=True),
        _clip_from_func("run", 0.72, 8, anim_run, loop=True),
        anim_jump(0.0),
        _clip_from_func("slide", 0.70, 4, anim_slide, loop=True),
        _clip_from_func("swim", 1.10, 8, anim_swim, loop=True),
        anim_hit(0.0),
        _clip_from_func("fall", 0.90, 8, anim_fall, loop=True),
    ]


# Ayakların zemine basması hedefleri (su hariç). Değer: klip başına izin verilen en düşük y.
GROUND_TARGET = {"idle": 0.0, "run": -0.005, "jump": -0.010, "slide": -0.010, "hit": -0.010, "fall": 0.0}


def skin_arrays(B):
    Ps, Js, Ws = [], [], []
    for parts in B.parts.values():
        for (V, F, J, W) in parts:
            Ps.append(V); Js.append(J); Ws.append(W)
    ibm = []
    for name, _, _ in BONES:
        M = np.eye(4); M[:3, 3] = -REST[name]
        ibm.append(M)
    return {"P": np.concatenate(Ps), "J": np.concatenate(Js), "W": np.concatenate(Ws),
            "joints": [b[0] for b in BONES], "ibm": ibm}


def fit_ground(clips, skin):
    """Her klibi kök yüksekliğini kaydırarak zemine oturtur (ayaklar y<0'a inmesin)."""
    for clip in clips:
        if clip["name"] not in GROUND_TARGET:
            continue
        dur = clip["duration"]
        miny = 1e9
        for k in range(24):
            pos = skin_pose(skin, clip, dur * k / 24.0)
            miny = min(miny, float(pos[:, 1].min()))
        delta = GROUND_TARGET[clip["name"]] - miny
        for ch in clip["channels"]:
            if ch[0] == "Hips" and ch[1] == 0:
                ch[3][:] = [(v[0], v[1] + delta, v[2]) for v in ch[3]]
        clip["groundShift"] = delta


# ---- pozu değerlendirme (üretici içi doğrulama) ----------------------------
def globals_at(clip, t):
    """Kemik dünya matrisleri: 4x4 numpy (döndürme + öteleme)."""
    N = len(BONES)
    T = {b[0]: np.array(b[2], dtype=float) for b in BONES}
    R = {b[0]: (0.0, 0.0, 0.0, 1.0) for b in BONES}
    if clip is not None:
        for bone, path, times, vals in clip["channels"]:
            if t <= times[0]:
                v = vals[0]
            elif t >= times[-1]:
                v = vals[-1]
            else:
                i = 0
                while i + 1 < len(times) and times[i + 1] <= t:
                    i += 1
                a = (t - times[i]) / (times[i + 1] - times[i])
                v0, v1 = vals[i], vals[i + 1]
                v = tuple(v0[c] * (1 - a) + v1[c] * a for c in range(len(v0)))
                if path == 1:
                    n = math.sqrt(sum(x * x for x in v)) or 1.0
                    v = tuple(x / n for x in v)
            if path == 0:
                T[bone] = np.array(v, dtype=float)
            elif path == 1:
                R[bone] = v
    G = {}
    for name, parent, _ in BONES:
        x, y, z, w = R[name]
        M = np.eye(4)
        M[:3, :3] = np.array([
            [1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
            [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
            [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)],
        ])
        M[:3, 3] = T[name]
        G[name] = (G[parent] @ M) if parent else M
    return G


def skin_pose(skin, clip, t):
    G = globals_at(clip, t)
    out = np.zeros((len(skin["P"]), 3))
    for k in range(4):
        w = skin["W"][:, k]
        if not np.any(w > 0):
            continue
        acc = np.zeros_like(out)
        for ji, jn in enumerate(skin["joints"]):
            m = (skin["J"][:, k] == ji) & (w > 0)
            if not np.any(m):
                continue
            M = G[jn] @ skin["ibm"][ji]
            acc[m] = skin["P"][m] @ M[:3, :3].T + M[:3, 3]
        out += acc * w[:, None]
    return out


# ---- GLB yazıcı ------------------------------------------------------------
class GlbWriter:
    def __init__(self):
        self.bin = bytearray()
        self.bufferViews = []
        self.accessors = []

    def view(self, data, target=None):
        while len(self.bin) % 4:
            self.bin.append(0)
        off = len(self.bin)
        self.bin.extend(data)
        bv = {"buffer": 0, "byteOffset": off, "byteLength": len(data)}
        if target is not None:
            bv["target"] = target
        self.bufferViews.append(bv)
        return len(self.bufferViews) - 1

    def accessor(self, arr, atype, ctype, target=None, minmax=False, normalized=False):
        arr = np.ascontiguousarray(arr)
        bv = self.view(arr.tobytes(), target)
        acc = {"bufferView": bv, "componentType": ctype, "count": int(arr.shape[0]), "type": atype}
        if normalized:
            acc["normalized"] = True
        if minmax:
            flat = arr.reshape(arr.shape[0], -1)
            acc["min"] = [float(v) for v in flat.min(axis=0)]
            acc["max"] = [float(v) for v in flat.max(axis=0)]
        self.accessors.append(acc)
        return len(self.accessors) - 1


def write_glb(path, B, clips):
    w = GlbWriter()
    mat_names = [m[0] for m in MATERIALS if m[0] in B.parts]

    materials = []
    for name in mat_names:
        base, metal, rough = dict((m[0], m[1]) for m in MATERIALS)[name]
        materials.append({
            "name": name,
            "pbrMetallicRoughness": {
                "baseColorFactor": list(base),
                "metallicFactor": metal,
                "roughnessFactor": rough,
            },
        })

    primitives = []
    allP, allF, allJ, allW = [], [], [], []
    vbase = 0
    tri_total = 0
    vert_total = 0
    for name in mat_names:
        Vs, Fs, Js, Ws = [], [], [], []
        n = 0
        for (V, F, J, W) in B.parts[name]:
            Vs.append(V)
            Fs.append(F + n)
            Js.append(J)
            Ws.append(W)
            n += len(V)
        V = np.concatenate(Vs)
        F = np.concatenate(Fs)
        J = np.concatenate(Js)
        W = np.concatenate(Ws)
        # Normaller: alan ağırlıklı yüzey normalleri
        tri = V[F]
        fn = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
        acc = np.zeros_like(V)
        for c in range(3):
            for k in range(3):
                np.add.at(acc, F[:, k], fn)
        ln = np.linalg.norm(acc, axis=1, keepdims=True)
        ln[ln < 1e-12] = 1.0
        Nrm = (acc / ln).astype(np.float32)
        pos_ok = ~np.isfinite(V).all(axis=1)
        assert not pos_ok.any(), "geçersiz köşe"

        a_pos = w.accessor(V.astype(np.float32), "VEC3", 5126, 34962, minmax=True)
        a_nrm = w.accessor(Nrm, "VEC3", 5126, 34962)
        a_jnt = w.accessor(J.astype(np.uint16), "VEC4", 5123, 34962)
        a_wgt = w.accessor(W.astype(np.float32), "VEC4", 5126, 34962)
        a_idx = w.accessor(F.reshape(-1).astype(np.uint32), "SCALAR", 5125, 34963)
        primitives.append({
            "attributes": {"POSITION": a_pos, "NORMAL": a_nrm, "JOINTS_0": a_jnt, "WEIGHTS_0": a_wgt},
            "indices": a_idx,
            "material": mat_names.index(name),
            "mode": 4,
        })
        allP.append(V); allF.append(F + vbase); allJ.append(J); allW.append(W)
        vbase += len(V); vert_total += len(V); tri_total += len(F)

    skin = {
        "joints": [1 + i for i in range(len(BONES))],
        "skeleton": 1,
    }
    # Ters bağlama matrisleri: bağlama pozu yalnızca öteleme (dönüş birim)
    ibm = np.zeros((len(BONES), 16), dtype=np.float32)
    for i, (name, _, _) in enumerate(BONES):
        p = REST[name]
        M = np.eye(4); M[:3, 3] = -p
        # glTF column-major
        ibm[i] = M.T.reshape(-1)
    skin["inverseBindMatrices"] = w.accessor(ibm, "MAT4", 5126)

    # 0: kök, 1..21: kemikler, 22: gövde mesh düğümü
    body_index = 1 + len(BONES)
    nodes = [{"name": "UrfaRunner"}]
    for name, parent, local in BONES:
        nodes.append({"name": name, "translation": [float(v) for v in local]})
    nodes.append({"name": "UrfaBody", "mesh": 0, "skin": 0})
    children = {i: [] for i in range(len(nodes))}
    for i, (name, parent, local) in enumerate(BONES):
        pnode = (BONE_INDEX[parent] + 1) if parent else 0
        children[pnode].append(i + 1)
    children[0].append(body_index)
    for ni, ch in children.items():
        if ch:
            nodes[ni]["children"] = ch

    animations = []
    for clip in clips:
        samplers, channels = [], []
        for bone, tpath, times, vals in clip["channels"]:
            t_arr = np.array(times, dtype=np.float32).reshape(-1, 1)
            v_arr = np.array(vals, dtype=np.float32)
            at = w.accessor(t_arr, "SCALAR", 5126, None, minmax=True)
            av = w.accessor(v_arr, "VEC4" if tpath == 1 else "VEC3", 5126)
            samplers.append({"input": at, "output": av, "interpolation": "LINEAR"})
            channels.append({"sampler": len(samplers) - 1,
                             "target": {"node": 1 + BONE_INDEX[bone],
                                        "path": "rotation" if tpath == 1 else "translation"}})
        animations.append({"name": clip["name"], "samplers": samplers, "channels": channels})

    gltf = {
        "asset": {"version": "2.0", "generator": "UrfaKosusu make_runner_glb.py"},
        "scene": 0,
        "scenes": [{"nodes": [0]}],
        "nodes": nodes,
        "meshes": [{"name": "UrfaRunnerMesh", "primitives": primitives}],
        "skins": [skin],
        "materials": materials,
        "animations": animations,
        "accessors": w.accessors,
        "bufferViews": w.bufferViews,
        "buffers": [{"byteLength": len(w.bin)}],
    }
    js = json.dumps(gltf, separators=(",", ":"), ensure_ascii=False).encode("utf-8")
    while len(js) % 4:
        js += b" "
    bn = bytes(w.bin)
    while len(bn) % 4:
        bn += b"\x00"
    total = 12 + 8 + len(js) + 8 + len(bn)
    blob = (struct.pack("<III", 0x46546C67, 2, total) +
            struct.pack("<II", len(js), 0x4E4F534A) + js +
            struct.pack("<II", len(bn), 0x004E4942) + bn)
    with open(path, "wb") as out_file:
        out_file.write(blob)
    return {"tris": tri_total, "verts": vert_total, "materials": len(materials), "bytes": total,
            "P": np.concatenate(allP), "F": np.concatenate(allF), "J": np.concatenate(allJ),
            "W": np.concatenate(allW)}


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, "..", "assets", "models", "runner.glb")
    out = os.path.normpath(out)
    B = build_body()
    clips = build_clips()
    fit_ground(clips, skin_arrays(B))
    info = write_glb(out, B, clips)
    skin = skin_arrays(B)
    print(f"yazildi: {out}")
    print(f"ucgen={info['tris']} kose={info['verts']} materyal={info['materials']} boyut={info['bytes']} bayt")
    rest = skin_pose(skin, None, 0.0)
    lo, hi = rest.min(axis=0), rest.max(axis=0)
    print(f"baglama pozu: x[{lo[0]:.3f},{hi[0]:.3f}] y[{lo[1]:.3f},{hi[1]:.3f}] z[{lo[2]:.3f},{hi[2]:.3f}]")
    for clip in clips:
        dur = clip["duration"]
        miny = 1e9
        maxy = -1e9
        for k in range(12):
            pos = skin_pose(skin, clip, dur * k / 11.0)
            miny = min(miny, float(pos[:, 1].min()))
            maxy = max(maxy, float(pos[:, 1].max()))
        print(f"klip {clip['name']:5s} sure={dur:.2f}s min_y={miny:+.3f} max_y={maxy:.3f} kanal={len(clip['channels'])}")


if __name__ == "__main__":
    main()
