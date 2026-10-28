#!/usr/bin/env python3
"""make-paint.py - the Paintball splats: our own textures, built from noise.

Writes into src/nolf1-modernizer/ASSETS/SFX/Paint/, which tools/build.ps1 packs
into Modernizer.rez. Nothing here is taken from any game; run it again to
rebuild the set (it is deterministic).

MODERN   Modern0..23: wet paint, four splat shapes in six bright colours, each a
         round blob with drips and spots and a glossy highlight.
CLASSIC  Classic0..15: one splat shape, its four CORNERS each a random pure
         colour (each channel full or none) blended across it. The engine's
         sprites take one colour for the whole object, so the blends are baked.

Each is a 128x128 32-bit DTX (header 164 bytes, the mip chain after it, BGRA),
with a one-frame SPR beside it naming the texture, the way the game's own
impact marks are stored.

    python tools/make-paint.py
"""

import math
import os
import random
import struct

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "src", "nolf1-modernizer", "ASSETS", "SFX", "Paint")
REZ_DIR = "SFX\\Paint\\"
SIZE = 128
MIPS = 5            # 128 .. 8

MODERN_COLOURS = [  # bright, one a splat
    (235, 30, 40), (255, 150, 0), (250, 225, 20),
    (40, 200, 60), (30, 110, 255), (220, 40, 210),
]
PURE = [(r * 255, g * 255, b * 255) for r in (0, 1) for g in (0, 1) for b in (0, 1)]


def write_dtx(path, mips):
    """mips: list of (w, h, bytes BGRA), largest first."""
    w, h = mips[0][0], mips[0][1]
    head = struct.pack("<Ii4H2i", 0, -5, w, h, len(mips), 0, 0, 0)
    extra = bytearray(12)
    extra[2] = 3                       # BPP_32
    head += bytes(extra) + bytes(128)  # no command string
    assert len(head) == 164
    with open(path, "wb") as f:
        f.write(head)
        for _, _, px in mips:
            f.write(px)


def write_spr(path, tex):
    name = tex.encode("ascii")
    with open(path, "wb") as f:
        f.write(struct.pack("<5I", 1, 15, 0, 0, 0))
        f.write(struct.pack("<H", len(name)) + name)


def mip_chain(rgba):
    """rgba: list of rows of (r,g,b,a) floats 0..1, SIZE square. Box-filtered,
    colour weighted by alpha so the see-through texels lend no dark fringe."""
    out = []
    cur = rgba
    n = SIZE
    for level in range(MIPS):
        px = bytearray()
        for y in range(n):
            for x in range(n):
                r, g, b, a = cur[y][x]
                px += bytes((int(b * 255 + 0.5), int(g * 255 + 0.5), int(r * 255 + 0.5), int(a * 255 + 0.5)))
        out.append((n, n, bytes(px)))
        if level == MIPS - 1:
            break
        m = n // 2
        nxt = []
        for y in range(m):
            row = []
            for x in range(m):
                s = [cur[2 * y + j][2 * x + i] for j in (0, 1) for i in (0, 1)]
                aw = sum(p[3] for p in s)
                if aw > 0:
                    c = tuple(sum(p[k] * p[3] for p in s) / aw for k in range(3))
                else:
                    c = (0.0, 0.0, 0.0)
                row.append((c[0], c[1], c[2], aw / 4.0))
            nxt.append(row)
        cur = nxt
        n = m
    return out


def splat_mask(seed):
    """Coverage 0..1 per texel: a lumpy blob, a few drips running out from it,
    and loose spots. Soft one-texel edge."""
    rnd = random.Random(seed)
    c = SIZE / 2.0
    r0 = SIZE * 0.24
    waves = [(rnd.randint(3, 9), rnd.uniform(0, 2 * math.pi), rnd.uniform(0.05, 0.16)) for _ in range(5)]
    drips = []
    for _ in range(rnd.randint(4, 7)):
        ang = rnd.uniform(0, 2 * math.pi)
        drips.append((ang, rnd.uniform(0.30, 0.46) * SIZE, rnd.uniform(2.0, 4.5)))
    spots = []
    for _ in range(rnd.randint(6, 12)):
        ang = rnd.uniform(0, 2 * math.pi)
        d = rnd.uniform(0.30, 0.46) * SIZE
        spots.append((c + math.cos(ang) * d, c + math.sin(ang) * d, rnd.uniform(1.5, 4.5)))
    m = [[0.0] * SIZE for _ in range(SIZE)]
    for y in range(SIZE):
        for x in range(SIZE):
            dx, dy = x + 0.5 - c, y + 0.5 - c
            r = math.hypot(dx, dy)
            th = math.atan2(dy, dx)
            edge = r0 * (1.0 + sum(a * math.sin(k * th + p) for k, p, a in waves))
            v = edge - r
            for ang, length, wid in drips:
                # distance to the drip's line from the centre out to its length
                ux, uy = math.cos(ang), math.sin(ang)
                t = dx * ux + dy * uy
                if 0.0 < t < length:
                    side = abs(-dx * uy + dy * ux)
                    taper = wid * (1.0 - 0.6 * t / length)
                    v = max(v, taper - side)
                    tip = math.hypot(dx - ux * length, dy - uy * length)
                    v = max(v, wid * 0.9 - tip)
            for sx, sy, sr in spots:
                v = max(v, sr - math.hypot(x + 0.5 - sx, y + 0.5 - sy))
            m[y][x] = max(0.0, min(1.0, v + 0.5))
    return m


def modern(shape, colour):
    m = splat_mask(1000 + shape)
    rgba = []
    c = SIZE / 2.0
    for y in range(SIZE):
        row = []
        for x in range(SIZE):
            a = m[y][x]
            # Wet: a soft highlight up and to the left, a little darker at the rim.
            hx, hy = (x - c * 0.75) / SIZE, (y - c * 0.75) / SIZE
            shine = max(0.0, 0.35 - math.hypot(hx, hy) * 1.6)
            k = 0.86 + 0.14 * a + shine
            row.append(tuple(min(1.0, colour[i] / 255.0 * k + shine * 0.5) for i in range(3)) + (a,))
        rgba.append(row)
    return rgba


def classic(seed):
    rnd = random.Random(5000 + seed)
    corners = [rnd.choice(PURE) for _ in range(4)]
    while len(set(corners)) < 2:
        corners = [rnd.choice(PURE) for _ in range(4)]
    m = splat_mask(777)          # one shape for every Classic splat
    rgba = []
    for y in range(SIZE):
        v = y / (SIZE - 1.0)
        row = []
        for x in range(SIZE):
            u = x / (SIZE - 1.0)
            col = [((1 - u) * (1 - v) * corners[0][i] + u * (1 - v) * corners[1][i]
                    + (1 - u) * v * corners[2][i] + u * v * corners[3][i]) / 255.0 for i in range(3)]
            row.append((col[0], col[1], col[2], m[y][x]))
        rgba.append(row)
    return rgba


def main():
    os.makedirs(OUT, exist_ok=True)
    n = 0
    for shape in range(4):
        for ci, col in enumerate(MODERN_COLOURS):
            name = "Modern%d" % (shape * len(MODERN_COLOURS) + ci)
            write_dtx(os.path.join(OUT, name + ".dtx"), mip_chain(modern(shape, col)))
            write_spr(os.path.join(OUT, name + ".spr"), REZ_DIR + name + ".dtx")
            n += 1
    for k in range(16):
        name = "Classic%d" % k
        write_dtx(os.path.join(OUT, name + ".dtx"), mip_chain(classic(k)))
        write_spr(os.path.join(OUT, name + ".spr"), REZ_DIR + name + ".dtx")
        n += 1
    print("wrote %d splats to %s" % (n, OUT))


if __name__ == "__main__":
    main()
