"""Converts 2D art to DS formats: comics, portraits, the Spooder Pod, sky, maps and fonts."""
import os, random, struct
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from assetlib import PALETTE as P, ROOT, rgb15, lz77, write, write_bin, c_array

UI = [(255,0,255), P["ink"], P["yellow"], (255,255,255), P["orange"], P["cyan"], P["navy"], P["purple"], P["silver"], (110,220,130), (255,80,90), (0x2B,0x35,0x6B), P["cream"], (130,136,170), (0x9A,0x7F,0xD8), (0x0C,0x10,0x24)]
A = lambda *p: os.path.join(ROOT, "assets", *p)

def quant(images, colors, first=16):
    """Quantises a list of RGB images to one shared palette. Returns index arrays offset by `first` and the palette."""
    strip = np.concatenate([np.array(i.convert("RGB")).reshape(-1, 3) for i in images]); n = len(strip); w = 1024; pad = (-n) % w
    q = Image.fromarray(np.concatenate([strip, np.repeat(strip[-1:], pad, 0)]).reshape(-1, w, 3)).quantize(colors, method=Image.Quantize.MEDIANCUT, kmeans=2, dither=Image.Dither.NONE)
    idx = np.array(q).flatten()[:n]; pal = (q.getpalette() + [0]*768)[:colors*3]; out, k = [], 0
    for i in images: m = i.width*i.height; out.append((idx[k:k+m].astype(int)+first).astype(np.uint8).reshape(i.height, i.width)); k += m
    return out, b"".join(struct.pack("<H", rgb15(pal[c*3:c*3+3])) for c in range(colors))

def pack(name, images, colors=240):
    """File layout: palette (colors x u16), then the pixels of every image, LZ77 compressed as one block."""
    idx, pal = quant(images, colors); data = lz77(pal + b"".join(i.tobytes() for i in idx)); write_bin(name + ".bin", data); return len(data)

def font(name, path, size, outline, chars=range(32, 127), thr=110, dy=0):
    """One byte per pixel: 0 clear, 1 outline, 2 fill. Anti-aliasing is thresholded so letters stay crisp on the LCD."""
    f = ImageFont.truetype(path, size); asc, desc = f.getmetrics(); H = asc + desc + 2*outline; W, off, data = [], [], b""
    for c in chars:
        w = max(1, int(round(f.getlength(chr(c)))) + 2*outline); im = Image.new("L", (w, H), 0); ImageDraw.Draw(im).text((outline, outline + dy), chr(c), font=f, fill=255); m = np.array(im) > thr; a = np.where(m, 2, 0).astype(np.uint8)
        if outline:
            g = np.zeros_like(m)
            for y in range(-outline, outline+1):
                for x in range(-outline, outline+1): g |= np.roll(np.roll(m, y, 0), x, 1)
            a = np.where(m, 2, np.where(g, 1, 0)).astype(np.uint8)
        W.append(w); off.append(len(data)); data += a.tobytes()
    rows = [r for r in range(H) if any(np.frombuffer(data[o:o+w*H], np.uint8).reshape(H, w)[r].any() for o, w in zip(off, W))]; t, b = rows[0], rows[-1]+1
    cut, off2, d2 = b - t, [], b""
    for o, w in zip(off, W): off2.append(len(d2)); d2 += np.frombuffer(data[o:o+w*H], np.uint8).reshape(H, w)[t:b].tobytes()
    s = c_array("u8", f"k{name}W", W, 24) + c_array("u16", f"k{name}O", off2, 16) + c_array("u8", f"k{name}D", list(d2), 40)
    return s + f"extern const Font k{name} = {{{cut}, {2*outline-1 if outline else 0}, k{name}W, k{name}O, k{name}D}};\n"

def sky():
    W, H, hz = 256, 256, 190; im = Image.new("RGB", (W, H)); px = im.load(); stops = [(0,(14,16,44)),(70,(27,30,82)),(130,(62,48,132)),(168,(112,74,168)),(190,(196,112,150)),(204,(92,70,140)),(256,(58,50,108))]
    for y in range(H):
        a, b = [(p, q) for p, q in zip(stops, stops[1:]) if p[0] <= y < q[0]][0]; t = round((y-a[0])/(b[0]-a[0])*8)/8; c = tuple(int(u+(v-u)*t) for u, v in zip(a[1], b[1]))
        for x in range(W): px[x, y] = c
    d = ImageDraw.Draw(im); r = random.Random(3)
    for _ in range(90):
        x, y = r.randrange(W), int(r.random()**1.4*130); px[x, y] = r.choice([(255,255,255),(200,220,255),(255,230,150)])
        if r.random() < .16 and 0 < x < W-1 and y: [px.__setitem__((x+a, y+b), (170,180,230)) for a, b in ((1,0),(-1,0),(0,1),(0,-1))]
    for col, lo, hi, step in (((92,66,146),14,40,13),((54,44,108),6,26,10)):
        x = 0
        while x < W: w = r.randrange(step-4, step+5); h = r.randrange(lo, hi); d.rectangle([x, hz-h, min(W-1, x+w), hz+3], fill=col); [px.__setitem__((min(W-1, x+2+r.randrange(max(1, w-3))), hz-r.randrange(3, h)), (255,216,130)) for _ in range(2)]; x += w+1
    return im

def halftone(d, box, c, step=5):
    x0, y0, x1, y1 = box
    for j, y in enumerate(range(y0, y1, step)):
        for x in range(x0 + (j % 2)*step//2, x1, step): d.point((x, y), fill=c)

def panel(d, box, fill, edge=P["ink"], r=5): d.rounded_rectangle([box[0]+2, box[1]+2, box[2]+2, box[3]+2], r, fill=(12,16,36)); d.rounded_rectangle(box, r, fill=fill, outline=edge, width=2)

def pod(city):
    B = lambda s: ImageFont.truetype(A("fonts", "Bangers-Regular.ttf"), s)
    im = Image.new("RGB", (256, 192), (43,53,107)); d = ImageDraw.Draw(im); halftone(d, (0,0,256,192), (58,70,132)); d.rectangle([0,0,255,19], fill=P["orange"]); d.line([0,20,255,20], fill=P["ink"], width=2)
    panel(d, (2,24,167,189), P["ink"], r=4); im.paste(city.map_image(160), (5,27)); panel(d, (171,24,253,66), P["navy"]); panel(d, (171,70,253,118), P["navy"])
    def button(y, text, fill): panel(d, (171,y,253,y+31), fill, r=8); d.line([176,y+3,248,y+3], fill=(255,255,255)); d.text((212, y+17), text, font=B(20), fill=(255,255,255), anchor="mm", stroke_width=2, stroke_fill=P["ink"])
    button(123, "SILK ZIP", P["purple"]); button(158, "ASK MILO", (52,120,196)); return im

def fullmap(city):
    S = 192; im = Image.new("RGB", (256, 192), (24,40,86)); im.paste(city.map_image(S), (0,0)); d = ImageDraw.Draw(im); d.rectangle([192,0,255,191], fill=(43,53,107)); halftone(d, (194,0,256,192), (58,70,132)); d.line([192,0,192,191], fill=P["ink"], width=2); return im

def build(city):
    head = '#pragma once\n#include "core/fx.h"\n'; sizes = {}
    for f in sorted(os.listdir(A("comics"))): sizes[f] = pack("comic_" + f[5:7], [Image.open(A("comics", f)).convert("RGB")])
    order = ["alfred_happy","spooder","mum","dad","lucy","lily","ella","baby","milo","villain","alfred_curious","alfred_surprised","alfred_determined","alfred_sleepy"]
    pack("pod", [pod(city), fullmap(city)] + [Image.open(A("portraits", n + ".png")).convert("RGB").resize((48,48), Image.LANCZOS) for n in order])
    for n in ("title_top","title_bottom","comic_page"): pack(n, [Image.open(A("ui", n + ".png")).convert("RGB")])
    pack("sky", [sky()], 48)
    s = '#include "ui/font.h"\n' + "".join(font(*a) for a in (("Big", A("fonts/Bangers-Regular.ttf"), 30, 2), ("Mid", A("fonts/Bangers-Regular.ttf"), 17, 1), ("Body", A("fonts/ComicNeue-Bold.ttf"), 14, 0)))
    s += "extern const u16 kUiPalette[16] = {" + ",".join(str(rgb15(c)) for c in UI) + "};\n"; write("fonts.cpp", s)
    sprites(); icon()
    print("comics:", sum(sizes.values())//1024, "KB for", len(sizes), "panels")

def sprites():
    """16x16 4bpp sprites in the UI palette, drawn large and reduced: arrows, markers and map blips."""
    pal = np.array(UI[1:], float); out = b""
    def add(fn):
        nonlocal out
        S = 16; im = Image.new("RGBA", (16*S, 16*S), (0,0,0,0)); fn(ImageDraw.Draw(im), S); a = np.array(im.resize((16,16), Image.LANCZOS)).astype(float)
        idx = np.argmin(((a[..., None, :3]-pal)**2).sum(-1), -1)+1; idx = np.where(a[..., 3] < 120, 0, idx).astype(np.uint8)
        for ty in (0,8):
            for tx in (0,8): t = idx[ty:ty+8, tx:tx+8].flatten(); out += bytes(t[0::2] | t[1::2] << 4)
    P_ = lambda pts, S: [(x*S, y*S) for x, y in pts]
    def arrow(c): return lambda d, S: (d.polygon(P_([(8,0),(16,15),(8,11),(0,15)], S), fill=P["ink"]), d.polygon(P_([(8,3),(13,12.6),(8,9.4),(3,12.6)], S), fill=c))
    def diamond(c): return lambda d, S: (d.polygon(P_([(8,0),(15,8),(8,16),(1,8)], S), fill=P["ink"]), d.polygon(P_([(8,2.6),(12.8,8),(8,13.4),(3.2,8)], S), fill=c), d.polygon(P_([(8,5.5),(10,8),(8,10.5),(6,8)], S), fill=P["ink"]))
    def blip(c, r=4): return lambda d, S: (d.ellipse([(8-r)*S,(8-r)*S,(8+r)*S,(8+r)*S], fill=P["ink"]), d.ellipse([(9.3-r)*S,(9.3-r)*S,(6.7+r)*S,(6.7+r)*S], fill=c))
    def heart(c): return lambda d, S: [d.polygon(P_([(1+k,6),(8,15-k*1.2),(15-k,6)], S), fill=f) or d.ellipse([(1+k)*S,(2+k)*S,(8.6-k*.2)*S,(9-k*.4)*S], fill=f) or d.ellipse([(7.4+k*.2)*S,(2+k)*S,(15-k)*S,(9-k*.4)*S], fill=f) for k, f in ((0,P["ink"]),(1.4,c))]
    for f in (arrow(P["yellow"]), arrow(P["cyan"]), diamond(P["yellow"]), diamond(P["cyan"]), arrow((255,255,255)), blip(P["yellow"], 5), blip((255,255,255)), blip(P["orange"], 5), heart((255,80,90)), heart((43,53,107))): add(f)
    write_bin("sprites.bin", out)

def icon():
    im = Image.open(A("portraits", "spooder.png")).convert("RGB").resize((32,32), Image.LANCZOS).quantize(15, dither=Image.Dither.NONE); q = Image.fromarray(np.array(im)+1); q.putpalette([255,0,255]+im.getpalette()[:45]); q.save(os.path.join(ROOT, "generated", "icon.gif"), transparency=0, optimize=False)
