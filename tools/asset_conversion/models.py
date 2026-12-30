"""Low-poly models: the articulated hero, enemies, collectibles and props. 1 unit = 1 metre."""
import math, os, random
import numpy as np
from PIL import Image, ImageDraw
from assetlib import DL, PALETTE as P, ROOT, c_array, hexw, write

SKIN, WHITE, HAIR = (255,217,194), (245,246,250), (92,68,54)
LIGHTS = 3

class M(DL):
    def __init__(self, tex, pid=1, lit=True, **kw): super().__init__(tex, 1.0); self.lit = lit; self.attr(pid, lights=LIGHTS if lit else 0, **kw); self.tex(None)
    def mat(self, c, glow=0.0): self.material(c, tuple(v*.62 for v in c), tuple(v*glow for v in c)) if self.lit else self.color(c)
    def ell(self, c, r, seg=8, rings=5, t0=0.0, t1=1.0, tex=None, uvw=None):
        """Smooth-shaded ellipsoid, optionally only a band of it."""
        def pt(i, j):
            t, a = math.pi*(t0+(t1-t0)*j/rings), 2*math.pi*i/seg; n = (math.sin(t)*math.sin(a), math.cos(t), math.sin(t)*math.cos(a))
            return tuple(c[k]+r[k]*n[k] for k in range(3)), tuple(n[k]/r[k] for k in range(3))
        for j in range(rings):
            for i in range(seg):
                q = [pt(i,j),pt(i,j+1),pt(i+1,j+1),pt(i+1,j)]
                if t0 == 0 and j == 0: q = [q[0],q[1],q[2]]
                elif t1 == 1 and j == rings-1: q = [q[0],q[1],q[3]]
                self.begin(0 if len(q) == 3 else 1)
                for p, n in q:
                    if self.lit: self.normal(n)
                    self.vert(p)
    def tube(self, a, b, ra, rb, seg=6, squash=1.0):
        a, b = np.array(a,float), np.array(b,float); d = b-a; d /= np.linalg.norm(d); u = np.cross(d,(0,0,1) if abs(d[2]) < .9 else (1,0,0)); u /= np.linalg.norm(u); v = np.cross(d,u)
        for i in range(seg):
            n = [u*math.cos(t)+v*math.sin(t)*squash for t in (2*math.pi*i/seg, 2*math.pi*(i+1)/seg)]
            q = [(a+n[0]*ra,n[0]),(a+n[1]*ra,n[1]),(b+n[1]*rb,n[1]),(b+n[0]*rb,n[0])]
            if np.dot(np.cross(q[1][0]-q[0][0],q[2][0]-q[0][0]), n[0]+n[1]) < 0: q.reverse()
            self.begin(1)
            for p, m in q:
                if self.lit: self.normal(m)
                self.vert(p)
    def boxy(self, a, b):
        x0,y0,z0 = a; x1,y1,z1 = b
        for n, q in (((1,0,0),[(x1,y0,z0),(x1,y0,z1),(x1,y1,z1),(x1,y1,z0)]),((-1,0,0),[(x0,y0,z0),(x0,y0,z1),(x0,y1,z1),(x0,y1,z0)]),((0,1,0),[(x0,y1,z0),(x1,y1,z0),(x1,y1,z1),(x0,y1,z1)]),
                     ((0,-1,0),[(x0,y0,z0),(x1,y0,z0),(x1,y0,z1),(x0,y0,z1)]),((0,0,1),[(x0,y0,z1),(x1,y0,z1),(x1,y1,z1),(x0,y1,z1)]),((0,0,-1),[(x0,y0,z0),(x1,y0,z0),(x1,y1,z0),(x0,y1,z0)])): self.poly(q, n, lit=self.lit)

def face_texture(): return Image.open(os.path.join(ROOT, "assets", "ui", "hero_face.png")).convert("RGB")
def lens_texture(): return Image.open(os.path.join(ROOT, "assets", "ui", "hero_lens.png")).convert("RGB")

def emblem_texture():
    S = 8; im = Image.new("RGB", (32*S, 32*S), P["navy"]); d = ImageDraw.Draw(im)
    for i in range(8):
        a = math.pi*2*i/8+.4; x, y = 16+12.6*math.cos(a), 16+12.6*math.sin(a); d.ellipse([(x-1.7)*S,(y-1.7)*S,(x+1.7)*S,(y+1.7)*S], fill=(255,255,255))
    d.ellipse([7.4*S,7*S,25*S,25*S], fill=P["yellow"]); d.ellipse([12.6*S,4.6*S,28*S,20.6*S], fill=P["navy"]); return im.resize((32,32), Image.LANCZOS)

def hero(tex):
    m = {}; navy = (52,66,132); W = lambda pid=1: M(tex, pid)
    h = W(2); h.mat(navy); h.ell((0,.40,0),(.46,.44,.44),9,6)                                       # hood, disproportionately large
    h.mat((255,255,255)); h.tex("face"); n = 6
    for j in range(2):                                                                             # open lower face
        for i in range(n):
            def pt(i, j):
                a = (i/n-.5)*2.3; t = math.pi*(.50+.31*j/2); q = (math.sin(t)*math.sin(a), math.cos(t), math.sin(t)*math.cos(a)); return (q[0]*.475, .40+q[1]*.455, q[2]*.455), q
            for k in ((i,j),(i,j+1),(i+1,j+1),(i+1,j)):
                p, q = pt(*k); h.begin(1); h.normal(q); h.vert(p, (64*k[0]/n, 32*k[1]/2))
    h.tex(None)
    for s in (-1,1):                                                                               # oversized luminous goggles
        c = np.array((s*.18,.50,.37)); f = np.array((s*.34,.05,.94)); f /= np.linalg.norm(f); u = np.cross((0,1,0),f); u /= np.linalg.norm(u); v = np.cross(f,u); R = lambda r,z,i,N=8: tuple(c+f*z+(u*math.cos(2*math.pi*i/N)+v*math.sin(2*math.pi*i/N))*r)
        h.mat(P["silver"]); [h.poly([R(.178,-.05,i),R(.178,-.05,i+1),R(.160,.06,i+1),R(.160,.06,i)], np.array(R(1,0,i+.5))-c, lit=True) for i in range(8)]
        h.mat((255,255,255), .55); h.tex("lens"); L = lambda i: (16-13.5*math.cos(2*math.pi*i/8), 16-13.5*math.sin(2*math.pi*i/8))
        for i in range(8):
            q = [(tuple(c+f*.10),(16,16)),(R(.160,.06,i),L(i)),(R(.160,.06,i+1),L(i+1))]; h.poly([v for v, _ in q], f, [t for _, t in q], lit=True)
        h.tex(None); h.mat(SKIN); h.ell((s*.48,.37,.0),(.07,.13,.09),5,4)                         # ears that stick out through the hood
        h.mat((190,196,214)); a, b, e = (s*.24,.76,0), (s*.30,1.0,.04), (s*.42,1.10,.10); h.tube(a,b,.022,.02,3); h.tube(b,e,.02,.02,3); h.mat(P["yellow"],.7); h.ell(e,(.055,)*3,5,3)
    h.mat((132,98,74))                                                                                    # the curl that no hood can hold down
    for x, y, z, X, Y, Z, w in ((-.05,.80,.02,-.11,.95,.02,.09),(-.11,.94,.02,-.01,1.01,.06,.06),(-.01,1.01,.06,.10,.95,.12,.045),(.05,.80,.08,.13,.91,.14,.05),(-.12,.93,.0,-.20,.99,-.03,.03)): h.tube((x,y,z),(X,Y,Z),w,w*.72,5)
    m["head"] = h
    t = W(); t.mat(navy); t.ell((0,.27,.02),(.275,.34,.255),9,6)                                    # rounded belly
    t.mat((150,96,60)); t.tube((0,.03,.01),(0,.11,.01),.285,.29,9)                                  # belt of household objects
    for x, z, c in ((.2,.22,P["orange"]),(-.2,.22,P["cyan"]),(.29,0,P["silver"]),(-.29,0,(120,200,110))): t.mat(c); t.boxy((x-.055,.0,z-.05),(x+.055,.15,z+.05))
    t.mat((255,255,255), .25); t.tex("emblem"); g = lambda x,y: (x, y, .02+.262*math.sqrt(max(0,1-(x/.275)**2-((y-.27)/.34)**2))+.008)
    for i in range(2):
        for j in range(2):
            x0, y0 = -.16+.16*i, .20+.15*j; t.poly([g(x0,y0),g(x0+.16,y0),g(x0+.16,y0+.15),g(x0,y0+.15)], (0,0,1), [(i*16,32-j*16),(i*16+16,32-j*16),(i*16+16,16-j*16),(i*16,16-j*16)], lit=True)
    m["torso"] = t
    a = W(3); a.mat(navy); a.tube((0,.03,0),(0,-.25,0),.085,.07,6); m["arm"] = a
    f = W(3); f.mat(navy); f.tube((0,0,0),(0,-.16,0),.07,.065,6); f.mat(P["silver"]); f.tube((0,-.13,0),(0,-.2,0),.115,.095,6); f.ell((0,-.27,0),(.105,.12,.105),6,4); m["glove"] = f
    l = W(3); l.mat(navy); l.tube((0,.04,0),(0,-.28,0),.115,.09,6); m["leg"] = l
    s = W(3); s.mat(navy); s.tube((0,0,0),(0,-.2,0),.09,.085,6); s.mat(WHITE); s.tube((0,-.14,0),(0,-.26,0),.105,.11,6); s.ell((0,-.27,.07),(.115,.09,.19),7,4); s.mat(P["orange"]); s.boxy((-.10,-.36,-.10),(.10,-.33,.23)); m["shoe"] = s
    for n_, (w0,w1,ln) in (("cape0",(.22,.31,.30)),("cape1",(.31,.36,.30))):
        c = W(4); c.attr(4, lights=LIGHTS, cull="none"); c.mat(P["yellow"], .18)
        c.poly([(-w0,0,0),(0,0,-.05),(0,-ln,-.06),(-w1,-ln,0)], (0,0,-1), lit=True); c.poly([(0,0,-.05),(w0,0,0),(w1,-ln,0),(0,-ln,-.06)], (0,0,-1), lit=True); m[n_] = c
    return m

def props(tex):
    m = {}; r = random.Random(6)
    k = M(tex, 5); k.mat((140,150,190), .12); k.ell((0,0,0),(.42,.36,.4),6,4); k.mat(P["yellow"], .8)
    for a in range(3): t = a*2.1; k.ell((.33*math.cos(t),.08*(a-1),.33*math.sin(t)),(.13,.13,.13),5,3)
    m["rock"] = k
    n = M(tex, 5); n.mat((255,190,60), .45); n.ell((0,0,0),(.6,.42,.42),7,4); n.ell((.34,.16,.05),(.3,.27,.3),6,3); n.ell((-.36,-.06,.08),(.27,.3,.28),6,3); m["nugget_item"] = n
    s = M(tex, 5); s.mat(P["cream"], .3); s.tube((0,.4,0),(0,-.1,0),.17,.16,6); s.ell((0,-.14,.12),(.17,.15,.3),6,4); s.mat(P["orange"], .4); s.tube((0,.42,0),(0,.3,0),.185,.185,6); m["sock"] = s
    g = M(tex, 6, lit=False, cull="none", fog=False)
    for i in range(12):
        a, b = 2*math.pi*i/12, 2*math.pi*(i+1)/12; c = lambda t,R,z: (R*math.cos(t),R*math.sin(t),z); q = P["yellow"] if i % 2 else P["orange"]
        g.poly([c(a,3.5,-.3),c(b,3.5,-.3),c(b,3.5,.3),c(a,3.5,.3)], None, None, q); g.poly([c(a,3.0,0),c(b,3.0,0),c(b,3.6,0),c(a,3.6,0)], None, None, tuple(int(v*.85) for v in q))
    m["ring"] = g
    b = M(tex, 40, lit=False, cull="none", fog=False, alpha=11)
    for i in range(6):
        a, e = 2*math.pi*i/6, 2*math.pi*(i+1)/6; c = lambda t,y: (1.4*math.cos(t),y,1.4*math.sin(t)); b.poly([c(a,0),c(e,0),c(e,7.5),c(a,7.5)], None, None, [P["yellow"],P["yellow"],(90,70,60),(90,70,60)])
    m["beacon"] = b
    # The Crumb Gang: Dennis's henchmen, all bread bin and no brains.
    e = M(tex, 7); e.mat((70,70,96)); [e.tube((s_*.16,.55,0),(s_*.17,.1,0),.12,.11,5) for s_ in (-1,1)]; e.mat((60,44,40)); [e.boxy((s_*.17-.12,0,-.12),(s_*.17+.12,.12,.24)) for s_ in (-1,1)]
    for i in range(4): e.mat(WHITE if i % 2 else (196,70,64)); e.tube((0,.5+i*.17,0),(0,.67+i*.17,0),.36-.02*i,.34-.02*i,7)
    e.mat(SKIN); e.ell((0,1.42,0),(.27,.29,.27),7,5); e.mat(P["ink"]); e.boxy((-.26,1.42,.12),(.26,1.55,.29)); e.mat(WHITE,.5); [e.boxy((s_*.11-.05,1.46,.2),(s_*.11+.05,1.53,.31)) for s_ in (-1,1)]
    e.mat((226,176,104)); e.ell((0,1.74,0),(.36,.17,.3),7,3); m["goon"] = e
    a = M(tex, 7); a.mat((196,70,64)); a.tube((0,0,0),(0,-.36,0),.11,.09,5); a.mat(SKIN); a.ell((0,-.44,0),(.12,.12,.12),5,3); m["goon_arm"] = a
    c = M(tex, 7); c.mat((150,164,186), .05); c.ell((0,.85,0),(.5,.9,.5),7,6)
    c.mat((255,255,255),.45); [c.tube((.5*math.cos(t),.5+.35*q,.5*math.sin(t)),(.5*math.cos(t+1.3),.75+.35*q,.5*math.sin(t+1.3)),.04,.04,3) for q in range(3) for t in (q,q+2.1,q+4.2)]; m["cocoon"] = c
    p = M(tex, 7); p.mat((150,156,184)); p.ell((0,0,0),(.16,.17,.3),6,4); p.ell((0,.2,.22),(.11,.12,.12),6,3); p.mat(P["orange"]); p.ell((0,.18,.36),(.04,.04,.08),4,2); p.mat((90,190,150)); p.tube((0,.08,.18),(0,.15,.2),.115,.11,6); m["pigeon"] = p
    w = M(tex, 7, cull="none"); w.mat((116,122,156)); w.poly([(0,0,.14),(.5,.05,.02),(.44,.04,-.2),(0,0,-.16)], (0,1,0), lit=True); m["wing"] = w
    l = M(tex, 5); l.mat(P["orange"], .3); l.ell((0,.5,0),(.5,.6,.5),8,5); l.mat((255,255,255)); l.tube((0,-.1,0),(0,-1.4,0),.02,.02,3); m["balloon"] = l
    t = M(tex, 5); t.mat((255,166,70), .15); t.ell((0,.28,0),(.17,.17,.32),6,4); t.ell((0,.52,.3),(.19,.17,.17),6,4); [t.poly([(s_*.17,.6,.3),(s_*.05,.66,.3),(s_*.14,.8,.3)], (0,0,1), lit=True) for s_ in (-1,1)]; t.tube((0,.3,-.28),(0,.75,-.42),.04,.04,4); [t.tube((x,.25,z),(x,0,z),.05,.05,4) for x in (-.1,.1) for z in (-.2,.2)]; m["cat"] = t
    o = M(tex, 5, cull="none"); o.mat((200,210,230), .2)
    for q in ([(-.35,.5,-.5),(.35,.5,-.5),(.45,1.1,-.55),(-.45,1.1,-.55)],[(-.3,.5,.45),(.3,.5,.45),(.4,1.1,.6),(-.4,1.1,.6)],[(-.35,.5,-.5),(-.3,.5,.45),(-.4,1.1,.6),(-.45,1.1,-.55)],[(.35,.5,-.5),(.3,.5,.45),(.4,1.1,.6),(.45,1.1,-.55)],[(-.35,.5,-.5),(.35,.5,-.5),(.3,.5,.45),(-.3,.5,.45)]): o.poly(q, (0,1,0), lit=True)
    o.mat(P["orange"]); o.tube((-.4,1.12,-.62),(.4,1.12,-.62),.05,.05,4); o.mat((60,60,80)); [o.tube((x-.03,.12,z),(x+.03,.12,z),.12,.12,6) for x in (-.3,.3) for z in (-.4,.4)]; m["trolley"] = o
    for i, col in enumerate((P["orange"],P["cyan"],(240,240,250))):
        v = M(tex, 13); v.mat(col); v.boxy((-.95,.35,-2.1),(.95,.95,2.1)); v.mat((70,80,120),.1); v.boxy((-.8,.95,-1.2),(.8,1.5,.9)); v.mat((50,50,66)); [v.boxy((s_*.95-.12,0,z-.35),(s_*.95+.12,.6,z+.35)) for s_ in (-1,1) for z in (-1.3,1.3)]; v.mat((255,250,200),1); [v.boxy((x-.18,.55,2.08),(x+.18,.8,2.14)) for x in (-.6,.6)]; v.mat((255,60,50),1); [v.boxy((x-.18,.55,-2.14),(x+.18,.8,-2.08)) for x in (-.6,.6)]; m[f"car{i}"] = v
    return m

def build(tex):
    tex.add("face", face_texture(), 16, wrap=""); tex.add("lens", lens_texture(), 16, wrap=""); tex.add("emblem", emblem_texture(), 16, wrap="")
    ms = {**hero(tex), **props(tex)}
    write("models.h", '#pragma once\n#include "core/fx.h"\n' + "".join(f"extern const u32 mdl_{k}[];\n" for k in ms))
    write("models.cpp", '#include "models.h"\n' + "".join(c_array("u32", f"mdl_{k}", v.words(), 10, hexw) for k, v in ms.items()))
    print("hero polygons:", sum(ms[k].tris+ms[k].quads for k in ("head","torso","cape0","cape1"))+2*sum(ms[k].tris+ms[k].quads for k in ("arm","glove","leg","shoe")), "| props:", {k: v.tris+v.quads for k, v in ms.items() if k in ("rock","nugget_item","goon","pigeon","car0")})
