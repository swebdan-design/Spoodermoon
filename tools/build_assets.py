#!/usr/bin/env python3
"""Builds everything in generated/ from the sources in assets/ and tools/. Usage: build_assets.py [city|all]"""
import math, os, sys
H = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [H, H + "/asset_conversion", H + "/city_generation"]
import textures as T
from assetlib import Textures, c_array, write, write_bin, lz77, PALETTE, hexw

what = sys.argv[1] if len(sys.argv) > 1 else "all"
write("sin_table.h", "#pragma once\n#include \"core/fx.h\"\nstatic const s16 kSin[1025] = {" + ",".join(str(round(math.sin(i/1024*math.pi/2)*4096)) for i in range(1025)) + "};\n")
tex = Textures()
for k, im in T.make().items(): tex.add(k, im, 16)
tex.add("moon", T.moon(), 16, transparent=True, wrap="")
tex.add_a5i3("glow", T.glow(32), PALETTE["yellow"]); tex.add_a5i3("glow_white", T.glow(16, 1.2), (255,255,255)); tex.add_a5i3("glow_cyan", T.glow(16, 1.4), PALETTE["cyan"])
from city import City
c = City(tex); c.build(); data, mesh = c.emit(); write("city_data.cpp", data); write("city_mesh.cpp", mesh)
print(f"city: {len(c.boxes)} boxes, {len(c.anchors)} anchors, {len(c.objs)} objects, {c.quads} polygons, {len(c.dl)*4//1024} KB of display lists, items {[sum(1 for i in c.items_out if i[0]==k) for k in range(3)]}")
if what == "all":
    import models, screens
    models.build(tex)
    screens.build(c)
write_bin("tex_vram.bin", lz77(bytes(tex.vram))); write_bin("tex_pal.bin", bytes(tex.pal))
write("textures.h", "#pragma once\n// Texture parameters with fixed VRAM addresses.\n" + "".join(f"#define TEX_{k.upper()} {hex(p)}u\n#define PAL_{k.upper()} {hex(b)}u\n" for k, (p, b, *_) in tex.info.items()) + f"#define TEX_VRAM_SIZE {len(tex.vram)}\n#define TEX_PAL_SIZE {len(tex.pal)}\n")
print(f"textures: {len(tex.vram)//1024} KB, palettes {len(tex.pal)} bytes")
