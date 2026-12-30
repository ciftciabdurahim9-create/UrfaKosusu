#!/usr/bin/env python3
"""PNG çözücü testi için fikstürler: tests/fixtures/png/ altına .png ve beklenen .rgba dosyaları yazar.
Renk tipleri 0/2/4/6, sıkıştırma: stored (level 0), sabit Huffman (Z_FIXED), dinamik (level 9).
Satırlar y%5 filtresiyle (0..4) süzülür; böylece tüm filtre yolları kapsanır."""
import os, random, struct, sys, zlib

W, H = 13, 9
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join("tests", "fixtures", "png")
CHANNELS = {0: 1, 2: 3, 4: 2, 6: 4}

def paeth(a, b, c):
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    if pa <= pb and pa <= pc: return a
    if pb <= pc: return b
    return c

def filter_rows(raw, stride, ch):
    out = bytearray()
    prev = bytearray(stride)
    for y in range(H):
        row = raw[y * stride:(y + 1) * stride]
        f = y % 5
        out.append(f)
        for x in range(stride):
            a = row[x - ch] if x >= ch else 0
            b = prev[x]
            c = prev[x - ch] if x >= ch else 0
            pred = [0, a, b, (a + b) >> 1, paeth(a, b, c)][f]
            out.append((row[x] - pred) & 0xFF)
        prev = row
    return bytes(out)

def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)

def make(ctype, mode, rnd):
    ch = CHANNELS[ctype]
    stride = W * ch
    # küçük değer kümesi: sıkıştırılabilir (dinamik blok seçilir)
    raw = bytes(rnd.choice([0, 40, 90, 200, 255]) for _ in range(stride * H))
    filtered = filter_rows(raw, stride, ch)
    if mode == "stored":
        comp = zlib.compress(filtered, 0)
    elif mode == "fixed":
        co = zlib.compressobj(9, zlib.DEFLATED, 15, 8, zlib.Z_FIXED)
        comp = co.compress(filtered) + co.flush()
    else:
        comp = zlib.compress(filtered, 9)
    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, ctype, 0, 0, 0))
    png += chunk(b"IDAT", comp)
    png += chunk(b"IEND", b"")
    # beklenen RGBA
    rgba = bytearray()
    for i in range(W * H):
        p = raw[i * ch:(i + 1) * ch]
        if ctype == 0: rgba += bytes([p[0], p[0], p[0], 255])
        elif ctype == 4: rgba += bytes([p[0], p[0], p[0], p[1]])
        elif ctype == 2: rgba += bytes([p[0], p[1], p[2], 255])
        else: rgba += bytes(p)
    return png, bytes(rgba)

def main():
    os.makedirs(OUT, exist_ok=True)
    names = {0: "gray", 2: "rgb", 4: "graya", 6: "rgba"}
    for ctype in (0, 2, 4, 6):
        for mode in ("stored", "fixed", "dynamic"):
            rnd = random.Random(ctype * 100 + len(mode))
            png, rgba = make(ctype, mode, rnd)
            base = os.path.join(OUT, f"{names[ctype]}_{mode}")
            open(base + ".png", "wb").write(png)
            open(base + ".rgba", "wb").write(rgba)
    print("fikstur yazildi:", OUT)

if __name__ == "__main__":
    main()
