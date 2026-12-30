#!/usr/bin/env python3
"""Synthesises the sound effects and composes placeholder tunes as 8-channel MOD files.

Everything is generated from oscillators and noise, so there are no licensing strings. To use your own
Synth Centric music, replace assets/audio/title.mod, city.mod or comic.mod with any MOD, XM, S3M or IT
file of the same base name and rebuild; see docs/ART_PIPELINE.md."""
import os, struct, wave
import numpy as np
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); OUT = os.path.join(ROOT, "assets", "audio"); R = np.random.default_rng(7)
def env(n, a, d, p=2.0): t = np.arange(n); e = np.clip(1 - (t-a)/max(1, d), 0, 1)**p; e[:a] = np.arange(a)/max(1, a); return e
def osc(f, n, sr, kind="sine"):
    ph = np.cumsum(np.broadcast_to(f, n)/sr); x = ph % 1
    return {"sine": np.sin(2*np.pi*ph), "saw": 2*x-1, "square": np.sign(.5-x), "tri": 4*np.abs(x-.5)-1}[kind]
def lp(x, c):
    y = np.zeros_like(x); s = 0.0; c = np.broadcast_to(c, len(x))
    for i in range(len(x)): s += c[i]*(x[i]-s); y[i] = s
    return y
def noise(n): return R.uniform(-1, 1, n)
SR = 16000
def sfx():
    s = {}; N = lambda t: int(t*SR); L = lambda a, b, n, p=1: a+(b-a)*np.linspace(0, 1, n)**p
    n = N(.22); s["jump"] = osc(L(260,760,n,.7), n, SR, "square")*env(n,20,n)*.5
    n = N(.5); s["moonjump"] = (osc(L(140,1100,n,1.6), n, SR, "tri")+.4*osc(L(210,1650,n,1.6), n, SR))*env(n,200,n,1.2)
    n = N(.28); s["attach"] = lp(noise(n), L(.8,.1,n))*env(n,8,N(.12))*1.2 + osc(L(1900,700,n,.4), n, SR, "tri")*env(n,4,N(.2),3)*.7
    n = N(.2); s["release"] = osc(L(520,980,n), n, SR, "tri")*env(n,10,n,2)*.6 + lp(noise(n), .3)*env(n,100,n)*.7
    n = N(.45); s["creak"] = osc(90+20*np.sin(np.linspace(0,14,n)), n, SR, "saw")*lp(noise(n), .05)*env(n,900,n)*4
    n = N(.16); s["land"] = osc(L(170,55,n,.5), n, SR)*env(n,6,n)+lp(noise(n), .2)*env(n,2,n,4)*.6
    n = N(.42); s["heavy"] = osc(L(140,32,n,.4), n, SR)*env(n,6,n,1.6)*1.2+lp(noise(n), .12)*env(n,2,n,2)*1.4
    n = N(.34); f = np.where(np.arange(n) < N(.07), 988, 1319); s["rock"] = osc(f, n, SR, "square")*env(n,8,n,1.6)*.4
    n = N(.8); k = (np.arange(n)/N(.09)).astype(int).clip(0,6); s["nugget"] = osc(np.array([523,659,784,1047,1319,1568,2093])[k], n, SR, "square")*env(n,8,n,1)*.4
    n = N(.06); s["menu"] = osc(880, n, SR, "square")*env(n,4,n)*.4
    n = N(.16); s["select"] = osc(np.where(np.arange(n) < N(.05), 660, 990), n, SR, "square")*env(n,4,n)*.4
    n = N(.3); s["page"] = lp(noise(n), L(.1,.7,n,2))*env(n,N(.12),N(.16),1)*1.3
    n = N(.14); s["punch"] = lp(noise(n), .5)*env(n,30,n,1.5)*.9+osc(L(300,120,n), n, SR, "tri")*env(n,4,n)*.5
    n = N(.3); s["impact"] = osc(L(420,60,n,.35), n, SR, "square")*env(n,3,n,2)*.5+lp(noise(n), .5)*env(n,2,N(.1),2)
    n = N(1.3); mix = np.zeros(n)
    for i, f in enumerate([392,523,659,784,1047]): o = N(.1*i); m = n-o; mix[o:] += (osc(f, m, SR, "square")*.25+osc(f*1.005, m, SR, "saw")*.2)*env(m,20,N(.8),1.4)
    s["success"] = mix
    n = N(.7); s["zip"] = osc(L(200,1500,n,2), n, SR, "saw")*env(n,600,n,1)*.35+lp(noise(n), L(.05,.6,n))*env(n,800,n,1)*.9
    n = N(.6); s["float"] = (osc(660+30*np.sin(np.linspace(0,30,n)), n, SR)+.5*osc(990, n, SR))*env(n,1800,n,1)*.6
    n = N(.5); s["trick"] = osc(600+400*np.sin(np.linspace(0,18,n))*np.linspace(1,0,n), n, SR, "tri")*env(n,40,n,1)*.6
    n = N(.55); s["splash"] = lp(noise(n), L(.7,.05,n,.5))*env(n,60,n,1.6)*1.5
    n = N(.25); s["ring"] = (osc(1319, n, SR)+osc(1976, n, SR)*.6)*env(n,4,n,1.6)*.6
    n = N(.22); s["talk"] = osc(np.where((np.arange(n)//N(.055)) % 2, 740, 1108), n, SR, "square")*env(n,4,n,.6)*.28
    n = N(.4); s["hurt"] = osc(L(500,130,n)+40*np.sin(np.linspace(0,60,n)), n, SR, "square")*env(n,4,n,1)*.45
    n = N(.1); s["step"] = lp(noise(n), .25)*env(n,10,n,3)*.7
    n = SR; w = lp(noise(n+2000), .16); w = w[:n]*np.clip(np.arange(n)/2000, 0, 1)+w[n:n+2000].repeat(1)[np.minimum(np.arange(n), 1999)]*np.clip(1-np.arange(n)/2000, 0, 1); s["wind"] = w*2.2
    return s
def write_wav(name, x, loop=False):
    x = np.clip(x/max(1e-6, np.abs(x).max())*.92, -1, 1); d = (x*127).astype(np.int8); u = (d.astype(int)+128).astype(np.uint8).tobytes(); body = b"fmt "+struct.pack("<IHHIIHH", 16, 1, 1, SR, SR, 1, 8)+b"data"+struct.pack("<I", len(u))+u+(b"\0" if len(u) & 1 else b"")
    if loop: body += b"smpl"+struct.pack("<9I6I", 60, 0, 0, 10**9//SR, 60, 0, 0, 0, 1, 0, 0, 0, 0, len(u)-1, 0)
    open(os.path.join(OUT, name+".wav"), "wb").write(b"RIFF"+struct.pack("<I", 4+len(body))+b"WAVE"+body)

# ---------------------------------------------------------------- tracker music
NOTES = {n: i for i, n in enumerate("C C# D D# E F F# G G# A A# B".split())}; PER = [856,808,762,720,678,640,604,570,538,508,480,453]
def period(n):
    k = NOTES[n[:-1]]; o = int(n[-1]); return int(PER[k] / 2**(o-1))
MSR = 8287
def instruments():
    I = []; add = lambda name, x, vol=64, loop=None: I.append((name, (np.clip(x/np.abs(x).max(), -1, 1)*126).astype(np.int8), vol, loop)); N = lambda t: int(t*16574)//2*2; S = 16574; L = lambda a, b, n, p=1: a+(b-a)*np.linspace(0, 1, n)**p
    n = N(.22); add("kick", osc(L(190,42,n,.25), n, S)*env(n,4,n,1.5)+noise(n)*env(n,1,60)*.3)
    n = N(.2); add("snare", lp(noise(n), .75)*env(n,2,n,2.4)+osc(L(260,170,n), n, S)*env(n,2,N(.09))*.7, 58)
    n = N(.05); h = noise(n); add("hat", (h-lp(h, .5))*env(n,1,n,2), 30)
    n = N(.24); h = noise(n); add("openhat", (h-lp(h, .5))*env(n,1,n,1.6), 26)
    c = 64; per = lambda f: np.concatenate([f(np.arange(c)/c)]*1); add("bass", np.tile(np.tanh(2.2*np.sin(2*np.pi*np.arange(c)/c)+.8*np.sin(4*np.pi*np.arange(c)/c)), 4), 60, (0, c*4))
    t = np.arange(16384)/S; f0 = S/64; sw = sum(np.sin(2*np.pi*f0*k*t)/k*(k < 3+26*np.exp(-t*9)) for k in range(1,28)); add("acid", sw*np.exp(-t*2.6), 40)
    t = np.arange(12000)/S; add("keys", (np.sin(2*np.pi*f0*2*t)+.35*np.sin(2*np.pi*f0*4*t)*np.exp(-t*8)+.25*np.sin(2*np.pi*f0*14*t)*np.exp(-t*30))*np.exp(-t*3.2), 42)
    n = 8192; q = np.arange(n)/n; pad = sum(np.sin(2*np.pi*k*q+R.uniform(0,6))/w for k, w in ((128,1),(127,1.4),(129,1.4),(256,2.5),(255,3),(384,5))); add("pad", pad, 26, (0, n))
    t = np.arange(9000)/S; add("lead", np.sign(np.sin(2*np.pi*f0*2*t+.6*np.sin(2*np.pi*6*t)*np.clip(t*4,0,1)))*np.exp(-t*2.4)*.6+np.sin(2*np.pi*f0*2*t)*np.exp(-t*2), 30)
    t = np.arange(4000)/S; add("stab", sum(np.sign(np.sin(2*np.pi*f0*2*r*t)) for r in (1, 1.189, 1.498))*np.exp(-t*14), 34)
    return I
def write_mod(name, title, inst, patterns, order):
    b = title.encode()[:20].ljust(20, b"\0")
    for i in range(31):
        if i < len(inst): nm, d, v, lo = inst[i]; b += nm.encode().ljust(22, b"\0")+struct.pack(">HBBHH", len(d)//2, 0, v, lo[0]//2 if lo else 0, (lo[1]-lo[0])//2 if lo else 1)
        else: b += b"\0"*22+struct.pack(">HBBHH", 0, 0, 0, 0, 1)
    b += bytes([len(order), 127])+bytes(order).ljust(128, b"\0")+b"8CHN"
    for p in patterns:
        for row in range(64):
            for ch in range(8): s, per, fx, arg = p.get((row, ch), (0, 0, 0, 0)); b += bytes([(s & 0xF0) | per >> 8, per & 255, (s & 15) << 4 | fx, arg])
    open(os.path.join(OUT, name+".mod"), "wb").write(b+b"".join(d.tobytes() for _, d, _, _ in inst))
KICK, SN, HAT, OH, BASS, ACID, KEYS, PAD, LEAD, STAB = range(1, 11)
def song(kind, inst):
    P = []; chords = {"city":[("A","C","E","G"),("F","A","C","E"),("D","F","A","C"),("E","G","B","D")], "title":[("D","F","A","C"),("A#","D","F","A"),("G","A#","D","F"),("A","C#","E","G")], "comic":[("E","G","B","D"),("C","E","G","B")]}[kind]
    def pat(level, ci, seed):
        r = np.random.default_rng(seed); p = {}; put = lambda row, ch, s, n, v=None: p.__setitem__((row, ch), (s, period(n), 12 if v is not None else 0, v or 0))
        brk = {"city":("k.h.s.hk.hkks.h.","k.hks.h..kk.s.hs"), "title":("k.h.s.h..hk.s.h.","k.h.s.hk.hk.s.ss"), "comic":("k...h...s...h...","k...h.k.s...h.h.")}[kind]
        for bar in range(4):
            ch4 = chords[(ci+bar) % len(chords)] if kind != "comic" else chords[(bar//2) % 2]; o = bar*16; line = brk[1 if bar == 3 else 0]
            for i, c in enumerate(line):
                if c == "k": put(o+i, 0, KICK, "C3")
                if c == "s": put(o+i, 1, SN, "C3", 64 if i % 8 == 4 else 34)
                if level > 0 and (c == "h" or i % 2 == 0): put(o+i, 2, OH if i == 14 else HAT, "C3", 30 if i % 4 == 2 else 16)
                elif level > 1: put(o+i, 2, HAT, "C3", 8)
            root = ch4[0]; pick = {"city":[(0,2),(3,2),(6,3),(8,2),(11,2),(14,3)],"title":[(0,2),(6,2),(8,2),(10,3),(14,2)],"comic":[(0,2),(7,2),(10,2)]}[kind]
            for q, oc in pick:
                if level or q in (0, 8): put(o+q, 3, BASS, root+str(oc-1), 60)
                if q+2 < 16 and (o+q+2, 3) not in p: p[(o+q+2, 3)] = (0, 0, 12, 0)
            put(o, 4, PAD, ch4[1]+"2", 22); put(o+(8 if kind != "comic" else 4), 5, KEYS, ch4[2]+"2", 34)
            for i, q in enumerate((2, 5, 10, 13) if kind == "city" else (3, 6, 12)): 
                if level and r.random() < .8: put(o+q, 5, KEYS if kind != "city" or i % 2 else STAB, ch4[(i+bar) % 4]+"2", 28+4*(i % 2))
            if level > 1:
                for q in range(0, 16, 2 if kind == "city" else 4):
                    if r.random() < .55: put(o+q, 6, ACID if kind == "city" else LEAD, ch4[r.integers(4)]+str(r.choice([2,2,3])), int(r.integers(20,34)))
        p[(0, 7)] = (0, 0, 15, {"city":4,"title":3,"comic":7}[kind]); p[(1, 7)] = (0, 0, 15, {"city":140,"title":130,"comic":112}[kind]); return p
    P = [pat(0,0,1), pat(1,0,2), pat(1,0,3), pat(2,0,4), pat(2,0,5), pat(2,0,6)]; write_mod(kind, "Spooder Moon "+kind, inst, P, [0,1,2,3,4,1,5,3] if kind != "comic" else [0,1,1,2])
if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True); [write_wav(k, v, k == "wind") for k, v in sfx().items()]; ins = instruments(); [song(k, ins) for k in ("title", "city", "comic")]
    print(sum(os.path.getsize(os.path.join(OUT, f)) for f in os.listdir(OUT))//1024, "KB of audio")
