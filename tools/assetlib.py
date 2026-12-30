"""Shared helpers: display list builder, texture/palette packing and C output."""
import math, os, struct
import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GEN = os.path.join(ROOT, "generated")

PALETTE = dict(navy=(0x15,0x1B,0x35), yellow=(0xFF,0xDC,0x45), silver=(0xDD,0xE8,0xEF), purple=(0x67,0x47,0xA5),
               cyan=(0x51,0xE5,0xFF), cream=(0xFF,0xF2,0xD2), ink=(0x11,0x11,0x16), orange=(0xFF,0x5A,0x1F))

def rgb15(c):
    r, g, b = (max(0, min(31, int(round(v * 31 / 255)))) for v in c[:3])
    return r | g << 5 | b << 10

class Textures:
    """Packs 3D textures into a VRAM image and their palettes into a palette image, at fixed addresses,
    so the formats can be baked straight into display lists."""
    LIMIT, PAL_LIMIT = 256 * 1024, 16 * 1024
    def __init__(self): self.vram, self.pal, self.info = bytearray(), bytearray(), {}
    def add(self, name, img, colors=16, transparent=False, wrap="ST", flip=""):
        img = img.convert("RGBA"); w, h = img.size
        assert w in (8,16,32,64,128,256) and h in (8,16,32,64,128,256), name
        a = np.array(img); mask = a[..., 3] < 128
        n = colors - (1 if transparent else 0)
        rgb = Image.fromarray(a[..., :3]).quantize(n, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
        idx = np.array(rgb).astype(int); pal = (rgb.getpalette() or [])[:n * 3]; pal += [0] * (n * 3 - len(pal))
        pal = [tuple(pal[i*3:i*3+3]) for i in range(n)]
        if transparent: idx = np.where(mask, 0, idx + 1); pal = [(255, 0, 255)] + pal
        while len(self.pal) % 16: self.pal.append(0)
        pbase = len(self.pal)
        for c in pal: self.pal += struct.pack("<H", rgb15(c))
        off = len(self.vram); f = idx.flatten().astype(np.uint8)
        if colors == 4: data = bytes(f[0::4] | f[1::4] << 2 | f[2::4] << 4 | f[3::4] << 6); fmt = 2
        elif colors == 16: data = bytes(f[0::2] | f[1::2] << 4); fmt = 3
        else: data = bytes(f.astype(np.uint8)); fmt = 4
        self.vram += data
        while len(self.vram) % 8: self.vram.append(0)
        self._reg(name, off, w, h, fmt, transparent, wrap, flip, pbase >> (3 if colors == 4 else 4))
    def add_a5i3(self, name, alpha, color):
        """Soft glow: alpha is a 0..1 array, one colour."""
        h, w = alpha.shape
        while len(self.pal) % 16: self.pal.append(0)
        pbase = len(self.pal)
        for i in range(8): self.pal += struct.pack("<H", rgb15(color))
        off = len(self.vram)
        self.vram += bytes((np.clip(alpha * 31, 0, 31).astype(np.uint8) << 3).flatten())
        self._reg(name, off, w, h, 6, False, "", "", pbase >> 4)
    def _reg(self, name, off, w, h, fmt, trans, wrap, flip, pb):
        p = off >> 3 | (int(math.log2(w)) - 3) << 20 | (int(math.log2(h)) - 3) << 23 | fmt << 26 | int(trans) << 29
        if "S" in wrap: p |= 1 << 16
        if "T" in wrap: p |= 1 << 17
        if "S" in flip: p |= 1 << 18
        if "T" in flip: p |= 1 << 19
        self.info[name] = (p, pb, w, h)
        assert len(self.vram) <= self.LIMIT and len(self.pal) <= self.PAL_LIMIT, "texture memory full"

class DL:
    """Builds a packed geometry-engine command list. Coordinates are in model units (1 = `scale` metres)."""
    NP = {0x10:1,0x20:1,0x21:1,0x22:1,0x23:2,0x24:1,0x29:1,0x2A:1,0x2B:1,0x30:1,0x31:1,0x40:1,0x41:0}
    def __init__(self, tex, scale=16.0):
        self.t, self.scale, self.c, self.mode, self.cur, self.col, self.tris, self.quads = tex, scale, [], None, "?", None, 0, 0
    def cmd(self, op, *p): assert len(p) == self.NP[op]; self.c.append((op, [int(v) & 0xFFFFFFFF for v in p]))
    def end(self): self.mode = None
    def attr(self, polyid=0, alpha=31, cull="back", fog=True, lights=0, mode=0, depth_equal=False):
        self.end(); self.cmd(0x29, lights | mode << 4 | {"front":1,"back":2,"none":3}[cull] << 6 | int(depth_equal) << 14 | int(fog) << 15 | alpha << 16 | polyid << 24)
    def tex(self, name):
        if name == self.cur: return
        self.end(); self.cur = name
        if name is None: self.cmd(0x2A, 0)
        else: p, pb, *_ = self.t.info[name]; self.cmd(0x2A, p); self.cmd(0x2B, pb)
    def begin(self, m):
        if self.mode != m: self.cmd(0x40, m); self.mode = m
    def color(self, c):
        v = rgb15(c)
        if v != self.col: self.cmd(0x20, v); self.col = v
    def material(self, diffuse, ambient=None, emission=(0,0,0)):
        self.end(); ambient = ambient or tuple(v * .55 for v in diffuse)
        self.cmd(0x30, rgb15(diffuse) | rgb15(ambient) << 16); self.cmd(0x31, rgb15(emission) << 16); self.col = None
    def normal(self, n):
        l = math.sqrt(sum(v*v for v in n)) or 1; q = [max(-512, min(511, int(round(v / l * 511)))) & 0x3FF for v in n]
        self.cmd(0x21, q[0] | q[1] << 10 | q[2] << 20)
    def vert(self, p, uv=None, col=None):
        if col is not None: self.color(col)
        if uv is not None: self.cmd(0x22, (int(round(uv[0]*16)) & 0xFFFF) | (int(round(uv[1]*16)) & 0xFFFF) << 16)
        x, y, z = (int(round(v / self.scale * 4096)) for v in p)
        assert all(-32768 <= v <= 32767 for v in (x, y, z)), p
        self.cmd(0x23, (x & 0xFFFF) | (y & 0xFFFF) << 16, z & 0xFFFF)
    def poly(self, pts, out=None, uv=None, col=None, lit=False):
        """3 or 4 points. `out` is a rough outward direction; the winding is fixed to match."""
        pts = [np.array(p, float) for p in pts]; n = np.cross(pts[1]-pts[0], pts[2]-pts[0])
        if np.linalg.norm(n) < 1e-9: n = np.cross(pts[2]-pts[0], pts[-1]-pts[0])
        o = list(range(len(pts)))
        if out is not None and np.dot(n, out) < 0: o.reverse(); n = -n
        cols = col if isinstance(col, list) else [col] * len(pts)
        self.begin(0 if len(pts) == 3 else 1)
        if lit: self.normal(n)
        for i in o: self.vert(pts[i], uv[i] if uv else None, cols[i])
        if len(pts) == 3: self.tris += 1
        else: self.quads += 1
    def words(self):
        """First word is the length, the layout glCallList expects."""
        out, i, c = [], 0, self.c
        while i < len(c):
            g = c[i:i+4]; i += 4
            out.append(sum(op << (8*k) for k, (op, _) in enumerate(g)))
            for _, p in g: out += p
        return [len(out)] + out

def c_array(ctype, name, vals, per=12, fmt=lambda v: str(int(v))):
    s = [f"extern const {ctype} {name}[] = {{"]
    for i in range(0, len(vals), per): s.append("  " + ",".join(fmt(v) for v in vals[i:i+per]) + ",")
    return "\n".join(s + ["};\n"])
hexw = lambda v: hex(int(v))

def write(name, text):
    os.makedirs(GEN, exist_ok=True); p = os.path.join(GEN, name)
    if not os.path.exists(p) or open(p).read() != text: open(p, "w").write(text)

def write_bin(name, data):
    os.makedirs(os.path.join(GEN, "bin"), exist_ok=True); open(os.path.join(GEN, "bin", name), "wb").write(data)

def lz77(data):
    """GBA/DS BIOS LZ77 (type 0x10), VRAM-safe (no distance-1 matches)."""
    out = bytearray(struct.pack("<I", 0x10 | len(data) << 8)); i, n, tab = 0, len(data), {}
    while i < n:
        flag = len(out); out.append(0)
        for b in range(8):
            if i >= n: break
            bl = bd = 0
            if i + 3 <= n:
                for j in reversed(tab.get(data[i:i+3], ())):
                    d = i - j
                    if d > 4096: break
                    if d < 2: continue
                    l = 3
                    while l < 18 and i + l < n and data[j+l] == data[i+l]: l += 1
                    if l > bl: bl, bd = l, d
                    if l == 18: break
            step = 1
            if bl >= 3: out[flag] |= 0x80 >> b; out += bytes([(bl-3) << 4 | (bd-1) >> 8, (bd-1) & 255]); step = bl
            else: out.append(data[i])
            for k in range(i, i + step):
                if k + 3 <= n:
                    q = tab.setdefault(data[k:k+3], []); q.append(k)
                    if len(q) > 48: del q[:16]
            i += step
    while len(out) % 4: out.append(0)
    return bytes(out)
