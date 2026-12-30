"""All 3D textures, drawn procedurally. Drop a PNG of the same size in assets/textures/<name>.png to replace one."""
import os, random
import numpy as np
from PIL import Image, ImageDraw
from assetlib import PALETTE as P, ROOT

def mix(a, b, t): return tuple(int(x + (y - x) * t) for x, y in zip(a, b))

def windows(seed, size, cols, rows, wall, frame, dark, lits, p_lit, mullion=False, ledge=None, wfrac=.62, hfrac=.62):
    r = random.Random(seed); im = Image.new("RGB", (size, size), wall); d = ImageDraw.Draw(im); cw, ch = size / cols, size / rows
    for j in range(rows):
        if ledge: d.rectangle([0, j*ch, size, j*ch+1], fill=ledge)
        run = r.random() < .15
        for i in range(cols):
            w, h = cw*wfrac, ch*hfrac; x, y = i*cw + (cw-w)/2, j*ch + (ch-h)/2 + 1
            lit = run or r.random() < p_lit; c = r.choice(lits) if lit else dark
            d.rectangle([x-1, y-1, x+w, y+h], fill=frame); d.rectangle([x, y, x+w-1, y+h-1], fill=c)
            if not lit: d.line([x+1, y+h-2, x+w-2, y+1], fill=mix(dark, (255,255,255), .22))
            elif r.random() < .35: d.rectangle([x, y, x+w-1, y+h*.4], fill=mix(c, (60,40,60), .3))      # half-drawn blind
            if mullion: d.line([x+w/2, y, x+w/2, y+h-1], fill=frame)
    return im

def noise(seed, size, base, amt, n):
    r = random.Random(seed); im = Image.new("RGB", (size, size), base); px = im.load()
    for _ in range(n):
        x, y, k = r.randrange(size), r.randrange(size), r.uniform(-amt, amt)
        px[x, y] = tuple(max(0, min(255, int(v + k))) for v in base)
    return im

def make():
    warm = [(255,220,120), (255,236,170), (255,196,96)]; cool = [(150,236,255), (196,246,255)]
    t = {}
    t["office"] = windows(1, 128, 8, 8, (112,116,160), (70,72,112), (38,44,86), warm+cool[:1], .36)
    t["brick"] = windows(2, 128, 6, 8, (176,96,84), (236,210,180), (52,42,72), warm, .33, True, wfrac=.44)
    d = ImageDraw.Draw(t["brick"]); r = random.Random(5)
    for _ in range(90): x, y = r.randrange(0,128,4), r.randrange(0,128,3); (t["brick"].getpixel((x,y)) == (176,96,84)) and d.line([x,y,x+3,y], fill=(150,78,72))
    t["glass"] = windows(3, 128, 12, 8, (72,132,176), (96,176,214), (44,82,136), cool+warm[:1], .30, ledge=(120,204,236), wfrac=.8, hfrac=.78)
    t["concrete"] = windows(4, 128, 5, 8, (170,164,176), (118,112,134), (50,50,84), warm, .30, True, ledge=(142,136,154), wfrac=.7, hfrac=.5)
    t["dark"] = windows(6, 128, 8, 8, (62,48,98), (96,70,150), (28,22,54), [P["orange"], (255,150,60), P["yellow"]], .2, wfrac=.4, hfrac=.8)
    s = Image.new("RGB", (128, 32), (60,54,84)); d = ImageDraw.Draw(s); r = random.Random(8)
    for i, c in enumerate([P["orange"], P["cyan"], P["yellow"], (120,220,140)]):
        x = i*32; d.rectangle([x+2,11,x+29,29], fill=mix(warm[1], c, .25)); d.rectangle([x+20,13,x+27,31], fill=(86,60,60)); d.rectangle([x+21,14,x+26,24], fill=(255,240,190))
        for k in range(8): d.rectangle([x+k*4,3,x+k*4+3,10], fill=c if k % 2 else P["cream"])
        d.rectangle([x,0,x+31,2], fill=P["ink"])
    t["shops"] = s
    im = Image.new("RGB", (32, 32), (150,160,180)); d = ImageDraw.Draw(im)
    for x in range(0,32,4): d.line([x,0,x,31], fill=(112,122,148)); d.line([x+1,0,x+1,31], fill=(182,192,206))
    d.rectangle([0,0,31,1], fill=(100,104,130)); t["metal"] = im
    im = noise(11, 32, (196,150,120), 10, 60); d = ImageDraw.Draw(im)
    for y in range(0,32,4): d.line([0,y,31,y], fill=(160,112,98))
    t["boards"] = im
    im = windows(12, 64, 2, 1, (236,214,180), (255,255,255), (60,60,100), warm[1:2], 1.0, True, wfrac=.36, hfrac=.4); d = ImageDraw.Draw(im)
    for y in range(0,64,6):
        for x in range(64):
            if im.getpixel((x,y)) == (236,214,180): im.putpixel((x,y), (212,186,156))
    t["house"] = im
    im = Image.new("RGB", (32, 32), (178,74,62)); d = ImageDraw.Draw(im)
    for y in range(0,32,8):
        d.line([0,y,31,y], fill=(112,40,48))
        for x in range((y//8%2)*4, 36, 8): d.line([x,y,x,y+7], fill=(140,52,52))
    t["tiles"] = im
    im = noise(13, 64, (92,88,120), 12, 500); d = ImageDraw.Draw(im); d.rectangle([0,0,63,63], outline=(70,66,98)); d.line([32,0,32,63], fill=(80,76,108)); d.line([0,32,63,32], fill=(80,76,108)); t["roof"] = im
    # Road: u runs across half a street (kerb to centre line), v along it.
    im = noise(14, 64, (58,58,88), 9, 700); d = ImageDraw.Draw(im); d.rectangle([0,0,13,63], fill=(134,130,156)); d.rectangle([14,0,15,63], fill=(180,176,196))
    for y in range(0,64,16): d.line([0,y,13,y], fill=(108,104,132))
    d.rectangle([61,4,63,27], fill=P["yellow"]); d.rectangle([61,36,63,59], fill=P["yellow"]); t["road"] = im
    im = noise(15, 32, (134,130,156), 9, 200); d = ImageDraw.Draw(im); d.line([0,0,31,0], fill=(108,104,132)); d.line([0,0,0,31], fill=(108,104,132)); t["pave"] = im
    im = noise(16, 32, (64,122,84), 20, 420); t["grass"] = im
    im = noise(17, 32, (36,66,128), 8, 100); d = ImageDraw.Draw(im)
    for x, y, l in ((2,5,9),(18,12,8),(7,20,12),(22,27,7)): d.line([x,y,x+l,y], fill=(92,150,206))
    t["water"] = im
    im = noise(18, 32, (54,132,88), 26, 420); t["leaf"] = im
    cont = Image.new("RGB", (32, 32), (230,230,230)); d = ImageDraw.Draw(cont)
    for x in range(0,32,4): d.line([x,2,x,29], fill=(176,176,176))
    d.rectangle([0,0,31,31], outline=(120,120,120)); t["container"] = cont
    from PIL import ImageFont
    f = lambda s: ImageFont.truetype(os.path.join(ROOT, "assets/fonts/Bangers-Regular.ttf"), s)
    def board(lines, bg, fg):
        im = Image.new("RGB", (128, 64), bg); d = ImageDraw.Draw(im); d.rectangle([0,0,127,63], outline=P["ink"], width=3)
        for (txt, size, y), c in zip(lines, fg): d.text((64, y), txt, font=f(size), fill=c, anchor="mm", stroke_width=2, stroke_fill=P["ink"])
        return im
    t["bill0"] = board([("SPOON",34,22),("IT'S A CITY",18,48)], P["purple"], [P["yellow"], P["cream"]])
    t["bill1"] = board([("NUGGETS",32,22),("NOW LEGALLY FOOD",15,48)], P["orange"], [P["cream"], P["yellow"]])
    t["bill2"] = board([("SYNTH",30,20),("CENTRIC",30,45)], P["navy"], [P["orange"], P["cyan"]])
    t["bill3"] = board([("MOONLIGHT+",25,20),("$9.99 PER NIGHT",17,47)], P["ink"], [P["cyan"], P["yellow"]])
    for k in list(t):
        p = os.path.join(ROOT, "assets/textures", k + ".png")
        if os.path.exists(p): t[k] = Image.open(p).convert("RGB")
    return t

def moon():
    S = 512; im = Image.new("RGBA", (S, S), (0,0,0,0)); d = ImageDraw.Draw(im); d.ellipse([8,8,S-8,S-8], fill=(255,226,110,255)); r = random.Random(4)
    sh = Image.new("RGBA", (S, S), (0,0,0,0)); sd = ImageDraw.Draw(sh); sd.ellipse([8,8,S-8,S-8], fill=(226,180,84,255)); sd.ellipse([-40,-30,S-70,S-70], fill=(0,0,0,0)); im.alpha_composite(sh)
    for x, y, q in ((170,150,46),(320,220,62),(210,330,38),(350,370,30),(120,250,22),(270,100,20),(400,160,18),(250,430,24)):
        d.ellipse([x-q,y-q,x+q,y+q], fill=(232,190,90,255)); d.ellipse([x-q+6,y-q+8,x+q+2,y+q+2], fill=(244,208,104,255))
    return im.resize((128,128), Image.LANCZOS)

def glow(n, power=2.0):
    y, x = np.mgrid[0:n, 0:n]; r = np.hypot(x - n/2 + .5, y - n/2 + .5) / (n/2); return np.clip(1 - r, 0, 1) ** power
