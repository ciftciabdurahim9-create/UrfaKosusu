#!/usr/bin/env python3
"""Test fikstürü üretici: iki kemikli bir çubuk, üst kemik 1 rad bükülür.
Bu bir karakter modeli DEĞİLDİR; yalnızca GLB/skinning/animasyon testleri içindir."""
import json, math, struct, sys

out = sys.argv[1] if len(sys.argv) > 1 else "tests/fixtures/rig_bend.glb"
buf = bytearray()
views, accs = [], []

def add_view(data):
    while len(buf) % 4:
        buf.append(0)
    off = len(buf)
    buf.extend(data)
    views.append({"buffer": 0, "byteOffset": off, "byteLength": len(data)})
    return len(views) - 1

def add_acc(view, count, ctype, typ, extra=None):
    a = {"bufferView": view, "componentType": ctype, "count": count, "type": typ}
    if extra: a.update(extra)
    accs.append(a)
    return len(accs) - 1

pos = [(-0.1,0,0),(0.1,0,0),(-0.1,1,0),(0.1,1,0),(-0.1,1,0),(0.1,1,0),(-0.1,2,0),(0.1,2,0)]
flat = [c for p in pos for c in p]
mn = [min(p[i] for p in pos) for i in range(3)]
mx = [max(p[i] for p in pos) for i in range(3)]
a_pos = add_acc(add_view(struct.pack("<24f", *flat)), 8, 5126, "VEC3", {"min": mn, "max": mx})
a_nrm = add_acc(add_view(struct.pack("<24f", *([0,0,1]*8))), 8, 5126, "VEC3")
a_jnt = add_acc(add_view(bytes([0,0,0,0]*4 + [1,0,0,0]*4)), 8, 5121, "VEC4")
a_wgt = add_acc(add_view(struct.pack("<32f", *([1,0,0,0]*8))), 8, 5126, "VEC4")
idx = [0,1,2,2,1,3, 4,5,6,6,5,7]
a_idx = add_acc(add_view(struct.pack("<12H", *idx)), 12, 5123, "SCALAR")
ibm = [1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1,   1,0,0,0, 0,1,0,0, 0,0,1,0, 0,-1,0,1]
a_ibm = add_acc(add_view(struct.pack("<32f", *ibm)), 2, 5126, "MAT4")
half = 0.5
a_t = add_acc(add_view(struct.pack("<2f", 0.0, 1.0)), 2, 5126, "SCALAR", {"min": [0.0], "max": [1.0]})
a_r = add_acc(add_view(struct.pack("<8f", 0,0,0,1, math.sin(half),0,0,math.cos(half))), 2, 5126, "VEC4")

gltf = {
  "asset": {"version": "2.0", "generator": "tools/make_fixture_glb.py"},
  "scene": 0,
  "scenes": [{"nodes": [0]}],
  "nodes": [
    {"name": "root", "children": [1, 2]},
    {"name": "upper", "translation": [0, 1, 0]},
    {"name": "skinned", "mesh": 0, "skin": 0},
  ],
  "meshes": [{"primitives": [{
      "attributes": {"POSITION": a_pos, "NORMAL": a_nrm, "JOINTS_0": a_jnt, "WEIGHTS_0": a_wgt},
      "indices": a_idx, "material": 0}]}],
  "skins": [{"joints": [0, 1], "inverseBindMatrices": a_ibm}],
  "materials": [{"name": "fixture", "pbrMetallicRoughness": {
      "baseColorFactor": [0.8, 0.6, 0.4, 1.0], "metallicFactor": 0.0, "roughnessFactor": 0.9}}],
  "animations": [{"name": "bend",
      "samplers": [{"input": a_t, "output": a_r, "interpolation": "LINEAR"}],
      "channels": [{"sampler": 0, "target": {"node": 1, "path": "rotation"}}]}],
  "buffers": [{"byteLength": len(buf)}],
  "bufferViews": views,
  "accessors": accs,
}
jtxt = json.dumps(gltf, separators=(",", ":")).encode()
while len(jtxt) % 4: jtxt += b" "
while len(buf) % 4: buf.append(0)
total = 12 + 8 + len(jtxt) + 8 + len(buf)
with open(out, "wb") as f:
    f.write(b"glTF" + struct.pack("<II", 2, total))
    f.write(struct.pack("<II", len(jtxt), 0x4E4F534A) + jtxt)
    f.write(struct.pack("<II", len(buf), 0x004E4942) + bytes(buf))
print("yazildi:", out, total, "bayt")
