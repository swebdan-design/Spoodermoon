"""Generates New Spoon City: colliders, silk anchors, display lists, collectibles, race routes and the map image."""
import math, random
import numpy as np
from PIL import Image, ImageDraw
from assetlib import DL, PALETTE as P, c_array, hexw

N, CELL = 8, 64.0
# C central, S suburb (Alfred Heights), P park (Moonlight Gardens), I industrial, H harbour, L lunar precinct, w water
DISTRICT = ["IILLCCwH",
            "IICCCCwH",
            "SICCCCwH",
            "SSCCPCwH",
            "SSCPPCCH",
            "SSSCCCCH",
            "SSSSCCHH",
            "SSSSSCHH"]
NAMES = dict(C="SPOON CENTRAL", S="ALFRED HEIGHTS", P="MOONLIGHT GARDENS", I="INDUSTRIAL ESTATE", H="CRUMB HARBOUR", L="LUNAR PRECINCT", w="NEW SPOON HARBOUR")
LX = [8, 9, 8, 11, 10, 8, 10, 8, 8]          # half street widths along x and z grid lines
LZ = [8, 8, 10, 8, 11, 9, 8, 9, 8]
FACES = {"+x": ((1,0,0), 1.0), "-x": ((-1,0,0), .50), "+z": ((0,0,1), .62), "-z": ((0,0,-1), .84)}

def shade(c, k, warm=0.0):
    cool = (k*.92, k*.95, k*1.12)
    return tuple(min(255, v*m + warm*w) for v, m, w in zip(c, cool, (90, 48, 10)))

class City:
    def __init__(self, tex):
        self.tex, self.r = tex, random.Random(20)
        self.boxes, self.anchors, self.objs, self.dl, self.spots = [], [], [], [0], []
        self.pid = 0; self.landmarks = {}; self.quads = 0; self.mapshapes = []
    # -- primitives
    def begin(self, cx, cz):
        self.ox, self.oz = (cx + .5) * CELL, (cz + .5) * CELL; self.cx, self.cz = cx, cz
    def new(self): d = DL(self.tex); self.pid = (self.pid + 1) % 40; self.id = 16 + self.pid; return d
    def L(self, x, y, z): return (x - self.ox, y, z - self.oz)
    def commit(self, bb, hi, lo=None, dist=90):
        def put(d):
            if d is None: return 0
            o = len(self.dl); self.dl += d.words(); self.quads += d.quads + d.tris; return o
        a, b = put(hi), (put(lo) if lo is not hi else None)
        if b is None: b = a
        x0,y0,z0,x1,y1,z1 = bb; self.objs.append(((x0+x1)/2,(y0+y1)/2,(z0+z1)/2,(x1-x0)/2,(y1-y0)/2,(z1-z0)/2,self.ox,self.oz,a,b,dist))
    def solid(self, x0, y0, z0, x1, y1, z1):
        self.boxes.append((x0,y0,z0,x1,y1,z1)); return len(self.boxes) - 1
    def anchor(self, x, y, z, box): self.anchors.append((x,y,z,box))
    def box(self, d, x0,y0,z0,x1,y1,z1, tex=None, top=None, col=(150,150,170), topcol=None, vpm=128/28, faces="+x-x+z-z", warm=.5, cap=True, fit=False):
        """Textured, gradient-lit box. vpm is texels per metre."""
        pts = {"+x": [(x1,z0),(x1,z1)], "-x": [(x0,z0),(x0,z1)], "+z": [(x0,z1),(x1,z1)], "-z": [(x0,z0),(x1,z0)]}
        d.tex(tex)
        for f, (n, k) in FACES.items():
            if f not in faces: continue
            (ax,az),(bx,bz) = pts[f]; w = math.hypot(bx-ax, bz-az)
            u = self.tex.info[tex][2] if fit and tex else round(w*vpm) if tex else 0; v = self.tex.info[tex][3] if fit and tex else (y1-y0)*vpm
            g = max(0, 1 - y0/14) * warm; lo = shade(col, k*.86, g); hi = shade(col, k*1.05, max(0, 1 - y1/14)*warm)
            if f in ("-x", "+z"): uv = [(0,v),(u,v),(u,0),(0,0)]
            else: uv = [(u,v),(0,v),(0,0),(u,0)]
            d.poly([self.L(ax,y0,az),self.L(bx,y0,bz),self.L(bx,y1,bz),self.L(ax,y1,az)], n, uv if tex else None, [lo,lo,hi,hi])
        if cap:
            d.tex(top); c = shade(topcol or col, 1.0)
            d.poly([self.L(x0,y1,z0),self.L(x1,y1,z0),self.L(x1,y1,z1),self.L(x0,y1,z1)], (0,1,0), [(0,0),((x1-x0)*4,0),((x1-x0)*4,(z1-z0)*4),(0,(z1-z0)*4)] if top else None, c)
    def tank(self, d, x, y, z, r, h, col, sides=6, cone=True):
        d.tex(None); ring = [(x+r*math.cos(2*math.pi*i/sides), z+r*math.sin(2*math.pi*i/sides)) for i in range(sides)]
        for i in range(sides):
            a, b = ring[i], ring[(i+1)%sides]; n = ((a[0]+b[0])/2-x, 0, (a[1]+b[1])/2-z); k = .72 + .3*n[0]/r - .15*n[2]/r
            d.poly([self.L(a[0],y,a[1]),self.L(b[0],y,b[1]),self.L(b[0],y+h,b[1]),self.L(a[0],y+h,a[1])], n, None, shade(col,k))
            if cone: d.poly([self.L(a[0],y+h,a[1]),self.L(b[0],y+h,b[1]),self.L(x,y+h+r*.6,z)], (n[0],1,n[2]), None, shade(col,k+.15))
    def blob(self, d, x, y, z, rx, ry, rz, col, tex=None, seg=6, rings=3, jitter=0, seed=0):
        r = random.Random(seed); P_ = []
        for j in range(rings+1):
            t = math.pi*j/rings; row = []
            for i in range(seg):
                a = 2*math.pi*i/seg; k = 1 + (r.uniform(-jitter, jitter) if 0 < j < rings else 0)
                row.append((x+rx*math.sin(t)*math.cos(a)*k, y+ry*math.cos(t), z+rz*math.sin(t)*math.sin(a)*k))
            P_.append(row)
        d.tex(tex)
        for j in range(rings):
            for i in range(seg):
                a, b, c, e = P_[j][i], P_[j][(i+1)%seg], P_[j+1][(i+1)%seg], P_[j+1][i]
                q = [a,b,c,e] if 0 < j < rings-1 else [a,c,e] if j == 0 else [a,b,c]
                m = np.mean(q, axis=0) - (x,y,z); n = m / np.array([rx,ry,rz])**2; n /= np.linalg.norm(n); k = .72 + .22*n[0] + .24*n[1] - .1*n[2]
                d.poly([self.L(*p) for p in q], n, [(0,0),(16,0),(16,16),(0,16)][:len(q)] if tex else None, shade(col,k))
    # -- anchors on a box
    def edge_anchors(self, x0,y0,z0,x1,y1,z1, bi, step=8, rows=True, o=.25):
        ys = [y1 - .3]
        if rows:
            y = y1 - 14
            while y > max(y0, 0) + 10: ys.append(y); y -= 14
        for y in ys:
            nx, nz = max(1, round((x1-x0)/step)), max(1, round((z1-z0)/step))
            for i in range(nx):
                x = x0 + (i+.5)*(x1-x0)/nx; self.anchor(x, y, z0-o, bi); self.anchor(x, y, z1+o, bi)
            for i in range(nz):
                z = z0 + (i+.5)*(z1-z0)/nz; self.anchor(x0-o, y, z, bi); self.anchor(x1+o, y, z, bi)
    # -- buildings
    def tower(self, x0, z0, x1, z1, h, style, setback=False, extras=True, sign=None):
        r = self.r; tint = {"office":(214,214,236),"brick":(255,216,200),"glass":(214,240,255),"concrete":(238,230,240),"dark":(230,210,255),"metal":(214,220,236),"boards":(240,220,206)}[style]
        k = r.uniform(.82, 1.05); tint = tuple(v*k for v in tint)
        hi, lo = self.new(), DL(self.tex)
        for d in (hi, lo): d.attr(self.id)
        parts = [(x0,z0,x1,z1,0,h)]
        if setback:
            m = min(x1-x0, z1-z0)*.17; hm = round(h*.45); parts = [(x0,z0,x1,z1,0,hm),(x0+m,z0+m,x1-m,z1-m,hm,h)]
        for i, (a,b,c,e,ya,yb) in enumerate(parts):
            bi = self.solid(a,ya,b,c,yb,e); self.mapshapes.append((a,b,c,e,yb))
            if yb >= 9: self.edge_anchors(a,ya,b,c,yb,e,bi)
            vpm = 128/28 if style not in ("metal","boards") else 6
            base = 4.5 if i == 0 and h > 10 and style not in ("metal","boards") else 0
            if base: self.box(hi, a,0,b,c,base,e,"shops",None,(225,225,235),vpm=32/4.5,cap=False,warm=.9)
            self.box(hi, a,ya+base,b,c,yb,e,style,"roof",tint,(190,184,214),vpm=vpm); self.box(lo, a,ya,b,c,yb,e,style,None,tint,(104,98,140),vpm=vpm)
            if yb == h and extras:   # rooftop furniture (visual parapet, tanks, vents)
                w, l = c-a, e-b; cx, cz = (a+c)/2, (b+e)/2; q = r.random()
                if w > 10 and l > 10:
                    if q < .4:
                        tx, tz = a+w*.28, b+l*.3; self.tank(hi, tx, yb+1.2, tz, 1.9, 3, (190,120,90)); self.box(hi,tx-1,yb,tz-1,tx+1,yb+1.2,tz+1,col=(90,80,90),cap=False); self.solid(tx-1.5,yb,tz-1.5,tx+1.5,yb+4.6,tz+1.5)
                    elif q < .75:
                        self.box(hi, a+w*.55,yb,b+l*.55,a+w*.55+3.4,yb+1.5,b+l*.55+2.6,"metal",None,(200,206,220),vpm=8); self.solid(a+w*.55,yb,b+l*.55,a+w*.55+3.4,yb+1.5,b+l*.55+2.6)
                    if r.random() < .45: self.box(hi, cx-.12,yb,cz-.12,cx+.12,yb+7,cz+.12,col=(150,150,170)); self.box(hi, cx-1.2,yb+4.6,cz-.1,cx+1.2,yb+4.8,cz+.1,col=(150,150,170))
                self.spots.append((cx, yb, cz, min(w, l)))
        if sign:
            y = h + .8; zc = z1 - .8; w = min(x1-x0-2, 14); cx = (x0+x1)/2
            hi.attr(self.id, cull="none"); hi.tex(sign); c = (255,255,255)
            hi.poly([self.L(cx-w/2,y,zc),self.L(cx+w/2,y,zc),self.L(cx+w/2,y+w/2,zc),self.L(cx-w/2,y+w/2,zc)], (0,0,1), [(0,64),(128,64),(128,0),(0,0)], c)
            hi.attr(self.id); self.box(hi, cx-w/2+1,h,zc-.5,cx-w/2+1.3,y,zc,col=(80,80,100),cap=False); self.box(hi, cx+w/2-1.3,h,zc-.5,cx+w/2-1,y,zc,col=(80,80,100),cap=False)
            bi = self.solid(cx-w/2,h,zc-.6,cx+w/2,y+w/2,zc+.45); self.edge_anchors(cx-w/2,h,zc-.6,cx+w/2,y+w/2,zc+.45,bi,rows=False)
        top = h + (8 if sign else 7); self.commit((x0,0,z0,x1,top,z1), hi, lo, 95)
    def tree(self, d, x, z, h, tall=False):
        self.box(d, x-.25,0,z-.25,x+.25,h*.6,z+.25,col=(120,84,70),cap=False); s = self.r.randrange(999); c = self.r.choice([(200,255,210),(170,240,200),(230,255,190)])
        self.blob(d, x,h*.78,z,h*.26 if tall else h*.36,h*.3,h*.26 if tall else h*.36,c,"leaf",5,3,.15,s)
        if tall: bi = self.solid(x-.5,0,z-.5,x+.5,h*.95,z+.5); [self.anchor(x+a,h*.93,z+b,bi) for a,b in ((.8,0),(-.8,0),(0,.8),(0,-.8))]
    def lamp(self, d, x, z, dx, dz):
        self.box(d, x-.12,0,z-.12,x+.12,7,z+.12,col=(120,124,150),cap=False); self.box(d, x-.15+min(0,dx*2),6.8,z-.15+min(0,dz*2),x+.15+max(0,dx*2),7.05,z+.15+max(0,dz*2),col=(120,124,150)); d.tex(None)
        q = .5; X, Z = x+dx*2, z+dz*2; d.poly([self.L(X-q,6.75,Z-q),self.L(X+q,6.75,Z-q),self.L(X+q,6.75,Z+q),self.L(X-q,6.75,Z+q)], (0,-1,0), None, (255,236,150))
    def house(self, x0, z0, x1, z1, h=3.4, hero=False):
        hi, lo = self.new(), DL(self.tex); r = self.r; tint = (255,240,200) if hero else r.choice([(255,230,220),(220,240,255),(255,250,220),(224,255,226),(250,220,240)]); roof = (150,190,255) if hero else r.choice([(255,255,255),(200,190,255),(190,230,210)])
        m, rh = 2.2, 1.3
        for d in (hi, lo):
            d.attr(self.id); self.box(d, x0,0,z0,x1,h,z1,"house",None,tint,cap=False,vpm=64/6.5 if not hero else 64/4.0)
            d.tex("tiles"); o = .5; A = [(x0-o,z0-o),(x1+o,z0-o),(x1+o,z1+o),(x0-o,z1+o)]; B = [(x0+m,z0+m),(x1-m,z0+m),(x1-m,z1-m),(x0+m,z1-m)]; N_ = [(0,.6,-1),(1,.6,0),(0,.6,1),(-1,.6,0)]
            for i in range(4):
                a,b,c,e = A[i],A[(i+1)%4],B[(i+1)%4],B[i]; w = math.hypot(b[0]-a[0],b[1]-a[1])*6
                d.poly([self.L(a[0],h-.1,a[1]),self.L(b[0],h-.1,b[1]),self.L(c[0],h+rh,c[1]),self.L(e[0],h+rh,e[1])], N_[i], [(0,16),(w,16),(w-12,0),(12,0)], shade(roof,[.85,1,.7,.6][i]))
            d.poly([self.L(p[0],h+rh,p[1]) for p in B], (0,1,0), [(0,0),((x1-x0)*6,0),((x1-x0)*6,(z1-z0)*6),(0,(z1-z0)*6)], shade(roof,1))
        self.box(hi, x1-m-1.4,h+rh,z0+m,x1-m-.4,h+rh+1.5,z0+m+1,"brick",None,(255,220,210)); self.solid(x1-m-1.4,h+rh,z0+m,x1-m-.4,h+rh+1.5,z0+m+1)
        self.solid(x0,0,z0,x1,h,z1); self.solid(x0+m,h,z0+m,x1-m,h+rh,z1-m); self.mapshapes.append((x0,z0,x1,z1,h+rh)); self.spots.append(((x0+x1)/2,h+rh,(z0+z1)/2,5))
        self.commit((x0-.5,0,z0-.5,x1+.5,h+rh+2,z1+.5), hi, lo, 70)
    # -- landmarks
    def water_tower(self, x, z, h=20):
        d = self.new(); d.attr(self.id)
        for a in (-1,1):
            for b in (-1,1): self.box(d, x+a*4-.5,0,z+b*4-.5,x+a*4+.5,h,z+b*4+.5,col=(196,104,84),cap=False); self.solid(x+a*4-.5,0,z+b*4-.5,x+a*4+.5,h,z+b*4+.5)
        self.tank(d, x,h,z,6.6,8,(214,226,240),8); d.attr(self.id,cull="none"); d.tex("bill0"); d.poly([self.L(x-5,h+1.5,z+6.7),self.L(x+5,h+1.5,z+6.7),self.L(x+5,h+6.5,z+6.7),self.L(x-5,h+6.5,z+6.7)],(0,0,1),[(0,64),(128,64),(128,0),(0,0)],(255,255,255))
        bi = self.solid(x-5.6,h,z-5.6,x+5.6,h+8,z+5.6); self.edge_anchors(x-6.5,h,z-6.5,x+6.5,h+8,z+6.5,bi,rows=False,o=.3); self.mapshapes.append((x-6,z-6,x+6,z+6,h+8))
        self.landmarks["water"] = (x,h+8,z); self.commit((x-7,0,z-7,x+7,h+13,z+7), d, d, 999)
    def big_spoon(self, x, z):
        d = self.new(); d.attr(self.id); self.box(d, x-5,0,z-5,x+5,2,z+5,"pave","pave",(230,226,240)); self.solid(x-5,0,z-5,x+5,2,z+5)
        self.box(d, x-1.2,2,z-.8,x+1.2,40,z+.8,"metal",None,(245,248,255),vpm=5,warm=.2); bi = self.solid(x-1.2,2,z-.8,x+1.2,42,z+.8); self.edge_anchors(x-1.2,2,z-.8,x+1.2,42,z+.8,bi)
        self.blob(d, x,51,z,8.5,13,2.6,(244,248,255),None,10,6); d.attr(self.id+1); self.blob(d, x,51.5,z+1.6,6.3,10,1.7,(150,164,200),None,8,4)
        for a, b, w in ((39,45,5),(45,57,8),(57,62,5)):
            bi = self.solid(x-w,a,z-1.8,x+w,b,z+1.8)
            for s in (-1,1): [self.anchor(x+s*(w+.4),y,z,bi) for y in (a+2,b-1)]
            for s in (-1,1): self.anchor(x,b-2,z+s*3.6,bi)
        self.mapshapes.append((x-8,z-2.5,x+8,z+2.5,62)); self.landmarks["spoon"] = (x,62,z); self.commit((x-9,0,z-5,x+9,64,z+5), d, d, 999)
    def nugget(self, x, y, z):
        d = self.new(); d.attr(self.id); self.box(d, x-.6,y,z-.6,x+.6,y+2,z+.6,col=(90,90,110),cap=False); self.blob(d, x,y+6,z,6.5,4.6,4.4,(255,186,74),"boards",8,5,.13,3)
        bi = self.solid(x-4.4,y+2.4,z-3,x+4.4,y+9.6,z+3); self.edge_anchors(x-6,y+2.4,z-4,x+6,y+9.6,z+4,bi,rows=False,o=.6); self.landmarks["nugget"] = (x,y+9.6,z); self.commit((x-7,y,z-5,x+7,y+11,z+5), d, d, 999)
    def dish(self, x, y, z, r):
        d = self.new(); d.attr(self.id); self.box(d, x-1,y,z-1,x+1,y+4,z+1,"metal",None,(220,226,240)); d.attr(self.id,cull="none"); d.tex(None); n = 8; C = (x,y+4,z)
        for i in range(n):
            a, b = 2*math.pi*i/n, 2*math.pi*(i+1)/n; p = lambda t: self.L(x+r*math.cos(t), y+4+r*.55+r*.35*math.sin(t), z+r*.75*math.sin(t)); k = .75+.3*math.cos(a)
            d.poly([self.L(*C),p(a),p(b)], None, None, [shade((150,160,190),k),shade((235,240,250),k),shade((235,240,250),k)])
        d.attr(self.id); self.box(d, x-.15,y+4,z-.15,x+.15,y+4+r*.8,z+.15,col=P["orange"]); bi = self.solid(x-1,y,z-1,x+1,y+4+r*.4,z+1); self.edge_anchors(x-1,y,z-1,x+1,y+4+r*.4,z+1,bi,rows=False); self.commit((x-r,y,z-r,x+r,y+r*1.6+4,z+r), d, d, 160)
    def crane(self, x, z, h, jib, axis=1):
        d = self.new(); d.attr(self.id); c = (255,190,60); self.box(d, x-1,0,z-1,x+1,h,z+1,"container",None,c,vpm=8); bi = self.solid(x-1,0,z-1,x+1,h,z+1); self.edge_anchors(x-1,0,z-1,x+1,h,z+1,bi)
        a, b = (-jib*.35, jib); q = (x+a,h-2.4,z-.6,x+b,h-1.2,z+.6) if axis else (x-.6,h-2.4,z+a,x+.6,h-1.2,z+b); self.box(d,*q,"container",None,c,vpm=8); bi = self.solid(*q)
        for t in range(int(a)+2, int(b), 5): self.anchor(*((x+t,h-2.8,z) if axis else (x,h-2.8,z+t)), bi)
        w = (x+a,h-5,z-1.2,x+a+3,h-2.4,z+1.2) if axis else (x-1.2,h-5,z+a,x+1.2,h-2.4,z+a+3); self.box(d,*w,col=(120,120,150)); self.solid(*w)
        self.commit((min(x-1,q[0]),0,min(z-1,q[2]),max(x+1,q[3]),h,max(z+1,q[5])), d, d, 999)
    def bridge(self, cx, cz):
        self.begin(cx, cz); x0, x1, z = cx*CELL-2, (cx+1)*CELL+2, (cz+.5)*CELL
        d = self.new(); d.attr(self.id); self.box(d, x0,-1.4,z-8,x1,0,z+8,col=(120,116,150),cap=False,warm=0); d.tex("road")
        for s in (-1,1): d.poly([self.L(x0,0,z),self.L(x1,0,z),self.L(x1,0,z+s*8),self.L(x0,0,z+s*8)],(0,1,0),[(64,0),(64,(x1-x0)*6.4),(0,(x1-x0)*6.4),(0,0)],(200,196,220))
        self.solid(x0,-1.4,z-8,x1,0,z+8); n = 12; f = lambda t: 26*math.sin(math.pi*min(1,max(0,t)))+1.2
        for s in (-1,1):
            zz = z + s*8.6
            for i in range(n):
                xa, xb = x0+(x1-x0)*i/n, x0+(x1-x0)*(i+1)/n; ya, yb = f(i/n), f((i+1)/n); c = (150,170,200)
                P_ = [(xa,ya),(xb,yb),(xb,yb+1.6),(xa,ya+1.6)]; d.tex(None)
                for o in (-.6,.6): d.poly([self.L(px,py,zz+o) for px,py in P_],(0,0,o),None,shade(c,.62 if o > 0 else .9))
                d.poly([self.L(xa,ya+1.6,zz-.6),self.L(xb,yb+1.6,zz-.6),self.L(xb,yb+1.6,zz+.6),self.L(xa,ya+1.6,zz+.6)],(0,1,0),None,shade(c,1.1)); d.poly([self.L(xa,ya,zz-.6),self.L(xb,yb,zz-.6),self.L(xb,yb,zz+.6),self.L(xa,ya,zz+.6)],(0,-1,0),None,shade(c,.45))
                bi = self.solid(xa,min(ya,yb),zz-.6,xb,max(ya,yb)+1.6,zz+.6)
                if min(ya,yb) > 8: self.anchor((xa+xb)/2,min(ya,yb)-.4,zz-s*.9,bi)
                if 0 < i: self.box(d, xa-.15,0,zz-.15,xa+.15,ya,zz+.15,col=(130,146,180),cap=False,warm=0)
            for x in (x0+1.5, x1-1.5): self.box(d, x-1.5,-4,zz-1.4,x+1.5,12,zz+1.4,"concrete",None,(255,240,220),vpm=6); bi = self.solid(x-1.5,-4,zz-1.4,x+1.5,12,zz+1.4); self.edge_anchors(x-1.5,0,zz-1.4,x+1.5,12,zz+1.4,bi,rows=False)
        self.mapshapes.append((x0,z-8,x1,z+8,.5)); self.landmarks["bridge"] = ((x0+x1)/2,28,z-8.6); self.commit((x0,-4,z-10,x1,29,z+10), d, d, 999)
    # -- districts
    def ground(self, cx, cz):
        k = DISTRICT[cz][cx]; d = DL(self.tex); d.attr(8, fog=True); x0, z0 = cx*CELL, cz*CELL; x1, z1 = x0+CELL, z0+CELL
        if k == "w":
            d.tex("water"); d.poly([self.L(x0,-3,z0),self.L(x1,-3,z0),self.L(x1,-3,z1),self.L(x0,-3,z1)],(0,1,0),[(0,0),(256,0),(256,256),(0,256)],(210,220,255))
            for X, n in ((x0,1),(x1,-1)): d.tex("pave"); d.poly([self.L(X,-3,z0),self.L(X,-3,z1),self.L(X,0,z1),self.L(X,0,z0)],(n,0,0),[(0,12),(256,12),(256,0),(0,0)],(150,146,180))
            self.commit((x0,-4,z0,x1,0,z1), d, d, 999); return
        ix0, ix1, iz0, iz1 = x0+LX[cx], x1-LX[cx+1], z0+LZ[cz], z1-LZ[cz+1]; self.inner = (ix0,iz0,ix1,iz1); g = (206,200,226); L = self.L
        d.tex("road")
        for q, w in (([(x0,z0),(x0,z1),(ix0,iz1),(ix0,iz0)],1),([(x1,z0),(x1,z1),(ix1,iz1),(ix1,iz0)],1),([(x0,z0),(x1,z0),(ix1,iz0),(ix0,iz0)],0),([(x0,z1),(x1,z1),(ix1,iz1),(ix0,iz1)],0)):
            uv = [(64, (p[w]-(z0 if w else x0))*6.4) if i < 2 else (0, (p[w]-(z0 if w else x0))*6.4) for i, p in enumerate(q)]; d.poly([L(p[0],0,p[1]) for p in q],(0,1,0),uv,g)
        t, c, s = {"S":("grass",(255,255,255),4),"P":("grass",(255,255,255),4)}.get(k, ("pave",(200,196,220),4)); d.tex(t)
        d.poly([L(ix0,0,iz0),L(ix1,0,iz0),L(ix1,0,iz1),L(ix0,0,iz1)],(0,1,0),[(0,0),((ix1-ix0)*s,0),((ix1-ix0)*s,(iz1-iz0)*s),(0,(iz1-iz0)*s)],c)
        self.commit((x0,-.1,z0,x1,.1,z1), d, d, 999)
    def street_props(self, trees):
        x0,z0,x1,z1 = self.inner; d = DL(self.tex); d.attr(12); m = 1.3
        for x, z, dx, dz in ((x0-m,z0+8,-1,0),(x1+m,z1-8,1,0),(x1-8,z0-m,0,-1),(x0+8,z1+m,0,1)): self.lamp(d,x,z,dx,dz)
        if trees:
            for x, z in ((x0-m,z1-12),(x1+m,z0+12)): self.tree(d,x,z,5.5)
        self.commit((x0-4,0,z0-4,x1+4,8,z1+4), d, None, 75); self.objs[-1] = self.objs[-1][:9] + (0,) + self.objs[-1][10:]
    def lots(self, nx, nz, gap):
        x0,z0,x1,z1 = self.inner; w, l = (x1-x0-gap*(nx-1))/nx, (z1-z0-gap*(nz-1))/nz
        return [(x0+i*(w+gap), z0+j*(l+gap), x0+i*(w+gap)+w, z0+j*(l+gap)+l) for j in range(nz) for i in range(nx)]
    def build(self):
        r = self.r; bill = 0
        for cz in range(N):
            for cx in range(N):
                self.begin(cx, cz); k = DISTRICT[cz][cx]; self.ground(cx, cz)
                if k == "w": continue
                x0,z0,x1,z1 = self.inner; mx, mz = (x0+x1)/2, (z0+z1)/2
                if k == "C":
                    c = max(0, 1 - math.hypot(cx-3.6, cz-2.6)/4.2); base = 20 + 40*c
                    if (cx,cz) == (5,2):     # Longlegs Industries
                        self.tower(x0+6,z0+6,x1-6,z1-6,84,"dark",True,False); d = self.new(); d.attr(self.id); y = 84; self.landmarks["longlegs"] = (mx,84,mz)
                        for a in (-1,1):
                            for b in (-1,1):
                                q = [(mx+a*8,mz+b*8),(mx+a*2,mz+b*2)]; d.tex(None); s = .5
                                for ox, oz in ((s,0),(-s,0),(0,s),(0,-s)): d.poly([self.L(q[0][0]-abs(oz)*2+0,y,q[0][1]-abs(ox)*2),self.L(q[0][0]+abs(oz)*2,y,q[0][1]+abs(ox)*2),self.L(q[1][0]+abs(oz),y+18,q[1][1]+abs(ox)),self.L(q[1][0]-abs(oz),y+18,q[1][1]-abs(ox))],(ox,0,oz),None,shade((150,120,210),.8+.3*(ox-oz)))
                        self.tank(d, mx,y+18,mz,4.5,1.6,P["orange"],8); self.solid(mx-4,y+18,mz-4,mx+4,y+19.6,mz+4); self.commit((mx-9,y,mz-9,mx+9,y+24,mz+9),d,d,999)
                    else:
                        n = r.choice([(1,2),(2,1),(2,2),(2,2),(2,2),(2,1)])
                        for i, q in enumerate(self.lots(*n, r.choice([5,6,7]))):
                            h = round(base*r.uniform(.6,1.35)); w, l = q[2]-q[0], q[3]-q[1]; st = r.choice(["office","brick","glass","concrete","office","glass"] if h > 24 else ["brick","concrete","office"])
                            sg = None
                            if r.random() < .28: sg = f"bill{bill%4}"; bill += 1
                            self.tower(*q, h, st, h > 34 and min(w,l) > 16 and r.random() < .5, True, sg)
                    self.street_props(r.random() < .6)
                    if (cx,cz) == (4,1): b = max(self.mapshapes[-4:], key=lambda s: (s[2]-s[0])*(s[3]-s[1])); self.nugget((b[0]+b[2])/2, b[4], (b[1]+b[3])/2)
                elif k == "S":
                    hero = (cx,cz) == (2,5); qs = self.lots(2,3,6)
                    if hero:
                        self.house(mx-8,mz-7,mx+8,mz+7,6.6,True); self.landmarks["house"] = (mx,7.9,mz); d = DL(self.tex); d.attr(12)
                        for q in ((x0+3,z0+4),(x1-4,z0+5),(x0+4,z1-4)): self.tree(d,*q,8)
                        self.tree(d,x1-5,z1-6,17,True); self.commit((x0,0,z0,x1,17,z1),d,d,110)
                    elif (cx,cz) == (1,4): self.water_tower(mx,mz); [self.house(*q) for q in ((x0,z0,x0+9,z0+8),(x1-9,z1-8,x1,z1),(x0,z1-8,x0+9,z1))]
                    else:
                        flats = r.randrange(6) if r.random() < .8 else -1; d = DL(self.tex); d.attr(12)
                        for i, q in enumerate(qs):
                            if i == flats: self.tower(q[0],q[1],q[2],q[3],r.choice([14,17,20]),"brick",False,True)
                            elif r.random() < .86: self.house(q[0]+3,q[1]+1,q[2]-4,q[3]-1.5)
                        for q in ((mx,z0+4),(mx,z1-4)): self.tree(d,*q,r.uniform(15,19),True)
                        self.tree(d,x0+1.4,mz+6,6); self.commit((x0,0,z0,x1,19,z1),d,d,120)
                    self.street_props(False)
                elif k == "P":
                    d = DL(self.tex); d.attr(12); pos = [(x0+r.uniform(3,x1-x0-3), z0+r.uniform(3,z1-z0-3)) for _ in range(9)]
                    if (cx,cz) == (4,3): self.big_spoon(mx,mz); pos = [q for q in pos if math.hypot(q[0]-mx,q[1]-mz) > 11]
                    elif (cx,cz) == (3,4):
                        d.tex("water"); ring = [(mx+13*math.cos(a*math.pi/4), mz+9*math.sin(a*math.pi/4)) for a in range(8)]; [d.poly([self.L(mx,.06,mz),self.L(ring[i][0],.06,ring[i][1]),self.L(ring[(i+1)%8][0],.06,ring[(i+1)%8][1])],(0,1,0),[(0,0),(48,0),(48,48)],(230,240,255)) for i in range(8)]; pos = [q for q in pos if math.hypot((q[0]-mx)/13,(q[1]-mz)/9) > 1.25]
                    else:                      # Municipal Pigeon Sanctuary
                        self.box(d, mx-1,0,mz-1,mx+1,18,mz+1,"boards",None,(230,200,170)); self.box(d, mx-6,18,mz-5,mx+6,24,mz+5,"house","tiles",(255,240,230),vpm=64/5); self.solid(mx-1,0,mz-1,mx+1,18,mz+1); bi = self.solid(mx-6,18,mz-5,mx+6,24,mz+5); self.edge_anchors(mx-6,18,mz-5,mx+6,24,mz+5,bi,rows=False); self.landmarks["pigeon"] = (mx,24,mz); self.mapshapes.append((mx-6,mz-5,mx+6,mz+5,24)); pos = [q for q in pos if math.hypot(q[0]-mx,q[1]-mz) > 9]
                    for i, q in enumerate(pos): self.tree(d,*q,r.uniform(14,20) if i % 2 else r.uniform(6,9), bool(i % 2))
                    self.commit((x0,0,z0,x1,24,z1),d,d,140); self.street_props(False)
                elif k == "I":
                    self.tower(x0,z0,x1,mz-3,r.choice([12,15]),"metal",False,True); self.tower(x0,mz+3,mx-3,z1,r.choice([18,22]),"boards",False,True); d = self.new(); d.attr(self.id)
                    for i in range(2):
                        X, Z, h = mx+7+i*9, mz+11, r.choice([34,40,46]); self.tank(d,X,0,Z,2.2,h,(210,120,100),6,False); bi = self.solid(X-1.8,0,Z-1.8,X+1.8,h,Z+1.8); self.edge_anchors(X-2,0,Z-2,X+2,h,Z+2,bi); d.tex(None); d.poly([self.L(X+a*1.6,h-.2,Z+b*1.6) for a,b in ((-1,-1),(1,-1),(1,1),(-1,1))],(0,1,0),None,(60,40,60)); self.mapshapes.append((X-2,Z-2,X+2,Z+2,h))
                    self.commit((mx+4,0,mz+8,mx+19,46,mz+14),d,d,999); self.street_props(False)
                    if (cx,cz) == (1,2): pass
                    if (cx+cz) % 2: self.crane(x1+3.5,z0-4,38,26,1)
                elif k == "H":
                    self.tower(x0,z0,mx-2,z1,r.choice([14,18]),"metal",False,True, "bill1" if cz == 3 else None); d = self.new(); d.attr(self.id); cs = [P["orange"],(80,150,220),(90,190,130),P["yellow"],(200,90,110)]
                    for j in range(3):
                        for i in range(2):
                            H = r.randrange(1,4); X, Z = mx+4+i*9, z0+3+j*13; bi = self.solid(X,0,Z,X+7,H*2.8,Z+5); self.mapshapes.append((X,Z,X+7,Z+5,H*2.8))
                            for q in range(H): self.box(d,X,q*2.8,Z,X+7,(q+1)*2.8,Z+5,"container","container" if q == H-1 else None,r.choice(cs),vpm=32/2.8,cap=q==H-1)
                            if H == 3: self.edge_anchors(X,0,Z,X+7,H*2.8,Z+5,bi,rows=False)
                    self.commit((mx+4,0,z0,mx+20,9,z1),d,d,120); self.crane(mx+1.5,mz+7,40,30,cz%2); self.street_props(False)
                elif k == "L":
                    self.tower(x0,z0,x1,mz-2,16,"glass",False,False); b = self.boxes[-1]; self.dish(mx-9,16,(z0+mz-2)/2,7); self.dish(mx+10,16,(z0+mz-2)/2,5)
                    self.tower(x0+2,mz+4,mx-2,z1,30 if cx == 2 else 24,"concrete",False,True,"bill3" if cx == 2 else None); self.tower(mx+4,mz+6,x1,z1-2,38 if cx == 3 else 20,"glass",False,True); self.landmarks["lab"] = (mx,16,z0+8); self.street_props(True)
        self.bridge(6, 2)
        # Sea around the city, one big quad per side.
        for x0_, z0_, x1_, z1_ in ((-120,-120,632,0),(-120,512,632,632),(-120,0,0,512),(512,0,632,512)):
            for i in range(4):
                h = x1_-x0_ > z1_-z0_; a = (x0_+(x1_-x0_)*i/4, z0_, x0_+(x1_-x0_)*(i+1)/4, z1_) if h else (x0_, z0_+(z1_-z0_)*i/4, x1_, z0_+(z1_-z0_)*(i+1)/4)
                self.ox, self.oz = (a[0]+a[2])/2, (a[1]+a[3])/2; d = DL(self.tex); d.attr(9); d.tex("water"); d.poly([self.L(a[0],-3,a[1]),self.L(a[2],-3,a[1]),self.L(a[2],-3,a[3]),self.L(a[0],-3,a[3])],(0,1,0),[(0,0),(600,0),(600,600),(0,600)],(150,170,220))
                # seawall on the city side
                d.tex("pave"); q = {(-120,-120):((a[0],0),(a[2],0),(0,0,-1)),(-120,512):((a[0],512),(a[2],512),(0,0,1)),(-120,0):((0,a[1]),(0,a[3]),(-1,0,0)),(512,0):((512,a[1]),(512,a[3]),(1,0,0))}[(x0_,z0_)]
                d.poly([self.L(q[0][0],-3,q[0][1]),self.L(q[1][0],-3,q[1][1]),self.L(q[1][0],0,q[1][1]),self.L(q[0][0],0,q[0][1])],q[2],[(0,12),(512,12),(512,0),(0,0)],(150,146,180)); self.commit((a[0],-4,a[1],a[2],0,a[3]),d,d,999)
        self.finish()
    # -- post-processing
    def inside(self, p, grow=0.0): return any(b[0]-grow < p[0] < b[3]+grow and b[1]-grow < p[1] < b[4]+grow and b[2]-grow < p[2] < b[5]+grow for b in self.boxes)
    def finish(self):
        A = [a for a in self.anchors if 0 < a[0] < N*CELL and 0 < a[2] < N*CELL and not self.inside(a[:3])]
        cell = lambda v: min(N-1, max(0, int(v // CELL)))
        A.sort(key=lambda a: cell(a[2])*N + cell(a[0])); self.anchors = A
        self.astart = [sum(1 for a in A if cell(a[2])*N + cell(a[0]) < c) for c in range(N*N+1)]
        self.bstart, self.blist = [0], []
        for cz in range(N):
            for cx in range(N):
                for i, b in enumerate(self.boxes):
                    lo = lambda v: -1e9 if v == 0 else v*CELL - 2
                    hi = lambda v: 1e9 if v == N-1 else (v+1)*CELL + 2
                    if b[3] > lo(cx) and b[0] < hi(cx) and b[5] > lo(cz) and b[2] < hi(cz): self.blist.append(i)
                self.bstart.append(len(self.blist))
        for b in self.boxes: assert min(b[3]-b[0], b[5]-b[2]) >= .99 or b[4]-b[1] < 3, b
        self.items()
    def items(self):
        """Moon rocks on rooftops and strung along the streets, nuggets on tall or famous places, socks in backyards."""
        r = random.Random(77); out = []; ok = lambda p: not self.inside(p, .8)
        def roof(p): return max([b[4] for b in self.boxes if b[0]-.5 < p[0] < b[3]+.5 and b[2]-.5 < p[1] < b[5]+.5], default=0)
        spots = [s for s in self.spots if s[1] >= 9]; r.shuffle(spots); spots.sort(key=lambda s: s[1])
        lm = self.landmarks; nug = [lm[k] for k in ("spoon","nugget","longlegs","water","pigeon","bridge","lab")]; hx, hy, hz = lm["house"]
        tall = [s for s in spots if s[1] > 30]; r.shuffle(tall)
        for s in tall:
            if len(nug) < 20 and all(math.dist(s[:3], q) > 30 for q in nug): nug.append(s[:3])
        for x, y, z in nug: out.append((1, x, max(y, roof((x, z)))+1.2, z))
        low = [s for s in spots if s[1] <= 34]; r.shuffle(low); n = 0
        for s in low:
            if n >= 44: break
            p = (s[0]+r.choice([-3,3]), s[1]+1.0, s[2]+r.choice([-3,3]))
            if ok(p) and s[3] > 9: out.append((0,)+p); n += 1
        lines = [(1,"z"),(2,"z"),(3,"z"),(4,"z"),(5,"z"),(2,"x"),(3,"x"),(4,"x"),(5,"x"),(6,"x"),(7,"x"),(6,"z"),(1,"x"),(7,"z")]; k = 0
        while n < 100:
            g, ax = lines[k % len(lines)]; k += 1; c = r.randrange(0, N-1)*CELL + 20
            for i in range(4):
                if n >= 100: break
                y = 13 + [4,0,0,4][i]; p = (c+i*9, y, g*CELL) if ax == "x" else (g*CELL, y, c+i*9)
                if ok(p) and all(math.dist(p, q[1:]) > 5 for q in out): out.append((0,)+p); n += 1
        n = 0
        for _ in range(4000):
            if n >= 25: break
            cx, cz = r.randrange(N), r.randrange(N)
            if DISTRICT[cz][cx] not in "SP": continue
            p = (cx*CELL+r.uniform(12,52), 1.0, cz*CELL+r.uniform(12,52))
            if ok(p) and all(math.dist(p, q[1:]) > 14 for q in out): out.append((2,)+p); n += 1
        self.items_out = out
    def map_image(self, size):
        S = 4; im = Image.new("RGB", (size*S, size*S), (24,40,86)); d = ImageDraw.Draw(im); k = size*S/(N*CELL)
        for cz in range(N):
            for cx in range(N):
                c = DISTRICT[cz][cx]
                if c == "w": continue
                d.rectangle([cx*64*k, cz*64*k, (cx+1)*64*k, (cz+1)*64*k], fill=(70,66,110))
                d.rectangle([(cx*64+LX[cx])*k, (cz*64+LZ[cz])*k, ((cx+1)*64-LX[cx+1])*k, ((cz+1)*64-LZ[cz+1])*k], fill={"S":(66,120,92),"P":(74,150,96)}.get(c,(96,92,140)))
        for a,b,c,e,h in sorted(self.mapshapes, key=lambda s: s[4]):
            t = min(1, h/70); col = tuple(int(u+(v-u)*t) for u, v in zip((140,136,190),(255,242,210))); d.rectangle([a*k,b*k,c*k,e*k], fill=col, outline=(40,34,70), width=2)
        return im.resize((size, size), Image.LANCZOS)
    def emit(self):
        fx = lambda v: int(round(v*4096)); s = ['#include "world/world.h"\n#include "rendering/city_mesh.h"\n#include "missions/game.h"\n']
        s.append("extern const Box kBoxes[] = {" + ",\n".join("{%d,%d,%d,%d,%d,%d}" % tuple(map(fx, b)) for b in self.boxes) + "};")
        s.append(c_array("u16","kCellBoxStart",self.bstart)); s.append(c_array("u16","kCellBoxes",self.blist)); s.append(c_array("u16","kCellAnchorStart",self.astart))
        s.append("extern const Anchor kAnchors[] = {" + ",\n".join("{%d,%d,%d,%d}" % (round(a[0]*16),round(a[1]*16),round(a[2]*16),a[3]) for a in self.anchors) + "};")
        w = sum(1 << (cz*N+cx) for cz in range(N) for cx in range(N) if DISTRICT[cz][cx] == "w"); s.append(f"u32 gWaterCells[2] = {{{w & 0xFFFFFFFF}u, {w >> 32}u}};")
        s.append(f"World gWorld;\nvoid worldInit() {{ gWorld = {{kBoxes, {len(self.boxes)}, kCellBoxStart, kCellBoxes, kAnchors, {len(self.anchors)}, kCellAnchorStart}}; }}")
        s.append("extern const Item kItems[] = {" + ",\n".join("{%d,{%d,%d,%d}}" % (k,fx(x),fx(y),fx(z)) for k,x,y,z in self.items_out) + f"}};\nextern const int kItemCount = {len(self.items_out)};")
        s.append("extern const char kDistrict[65] = \"" + "".join(DISTRICT) + "\";")
        # Named places for missions: big accessible roofs, street corners, and race routes made of rings.
        hx, hy, hz = self.landmarks["house"]; big = [q for q in self.spots if q[3] > 10 and 10 < q[1] < 60 and not self.inside((q[0], q[1]+1, q[2]), .6)]
        tut = min(range(len(big)), key=lambda i: abs(math.hypot(big[i][0]-hx, big[i][2]-hz)-85) + (0 if 14 <= big[i][1] <= 30 else 200)); s.append("extern const Roof kRoofs[] = {" + ",".join("{{%d,%d,%d},%d}" % tuple(map(fx, q)) for q in big) + f"}};\nextern const int kRoofCount = {len(big)};\nextern const int kTutorialRoof = {tut};")
        st = [(x*CELL, 0, z*CELL+24) for z in range(1, 7) for x in range(1, 6)]; st = [q for q in st if not self.inside((q[0], 1, q[2]), 1.5)]; s.append("extern const Vec kStreets[] = {" + ",".join("{%d,%d,%d}" % tuple(map(fx, q)) for q in st) + f"}};\nextern const int kStreetCount = {len(st)};")
        G = lambda x, z, y: (x*CELL, y, z*CELL); wave = [15, 9, 18, 11]
        def route(pts):
            out = []
            for (x0,z0), (x1,z1) in zip(pts, pts[1:]):
                n = max(1, round((abs(x1-x0)+abs(z1-z0))*2)); out += [G(x0+(x1-x0)*i/n, z0+(z1-z0)*i/n, wave[(len(out)+i)%4]) for i in range(n)]
            return out + [G(*pts[-1], 14)]
        races = [("ROOFTOP RUMBLE", route([(3,5),(3,3),(5,3)]), 50), ("BIG SPOON LOOP", route([(5,4),(5,5),(3,5),(3,3),(4,3)]), 75), ("GRAND TOUR", route([(2,2),(2,5),(5,5),(5,1),(3,1)]), 120)]
        for i, (n, r_, par) in enumerate(races):
            r_ = [next((x, y+k, z) for k in (0,4,8,12,16,20,26) if not self.inside((x, y+k, z), 2.2)) for x, y, z in r_]; s.append(f"static const Vec kRings{i}[] = {{" + ",".join("{%d,%d,%d}" % tuple(map(fx, q)) for q in r_) + "};"); races[i] = (n, r_, par)
        self.races = races; s.append("extern const Race kRaces[RACE_COUNT] = {" + ",".join(f'{{"{n}",kRings{i},{len(r_)},{par*60}}}' for i, (n, r_, par) in enumerate(races)) + "};")
        names = ["house","spoon","nugget","longlegs","water","pigeon","bridge","lab"]; s.append("extern const Vec kLandmarks[] = {" + ",".join("{%d,%d,%d}" % tuple(map(fx, self.landmarks[n])) for n in names) + "};")
        mesh = '#include "rendering/city_mesh.h"\n' + c_array("u32","kCityDL",self.dl,10,hexw) + "extern const CityObj kCityObjs[] = {" + ",\n".join("{{%d,%d,%d},%d,%d,%d,%d,%d,%d,%d,%d}" % (*map(fx,o[:6]),fx(o[6]),fx(o[7]),o[8],o[9],int(o[10])) for o in self.objs) + f"}};\nextern const int kCityObjCount = {len(self.objs)};\n"
        return "\n".join(s) + "\n", mesh
