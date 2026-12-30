"""Alfred Alfonze, drawn as reusable vector parts.

The likeness comes from features observed in the reference photograph, never from its pixels: a broad
face with full, very rosy cheeks tapering to a small chin, a high bare forehead, soft brown hair clipped
short at the sides and combed across, a wispy curl on top, dark grey-brown almond eyes with long lashes
under pale brows, a round pink nose, ears that stick out, and a small lopsided smile with the tongue just
showing. His everyday outfit is an orange jumper with a dinosaur."""
import math
INK, NAVY, YEL, SIL, PUR, CYA, CRE, ORA = "#111116", "#26315f", "#FFDC45", "#DDE8EF", "#6747A5", "#51E5FF", "#FFF2D2", "#FF5A1F"
SKIN, SKIN2, BLUSH, HAIR, HAIR2, HAIR3, BROW = "#FFD9C2", "#EDA990", "#F4797C", "#4A372C", "#7A5C48", "#A5805F", "#93705A"

def limb(pts, w, col, ink=5):
    d = "M" + " L".join(f"{x},{y}" for x, y in pts) if len(pts) != 3 else "M{},{} Q{},{} {},{}".format(*pts[0], *pts[1], *pts[2])
    return f'<path d="{d}" fill="none" stroke="{INK}" stroke-width="{w+ink*2}" stroke-linecap="round" stroke-linejoin="round"/><path d="{d}" fill="none" stroke="{col}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/>'
def g(s, x=0, y=0, k=1, r=0, flip=False): return f'<g transform="translate({x} {y}) rotate({r}) scale({-k if flip else k} {k})">{s}</g>'

# Proportions measured from the reference, in units of half the eye spacing (36): hairline -78 rising to one
# side, crown -118, tuft -155, nose base 36, mouth 66, chin 112, cheeks widest (78) level with the mouth.
LIP, IRIS = "#EE9590", "#54483F"
def eye(x, e, s):
    rx, up, lo = {"happy":(21,17,12),"curious":(21,20,14),"surprised":(21,24,18),"determined":(21,13,11)}[e]; lk = {"curious":4}.get(e, 0); r = {"surprised":13}.get(e, 14)
    shape = f"M{x-rx},{3} Q{x-4},{-up-6} {x+rx},{0} Q{x+2},{lo+7} {x-rx},{3} Z"; uid = f"e{e}{int(x)}"
    o = f'<clipPath id="{uid}"><path d="{shape}"/></clipPath><path d="{shape}" fill="#FFFDF8"/><g clip-path="url(#{uid})"><circle cx="{x+lk}" cy="-1" r="{r}" fill="{IRIS}"/><circle cx="{x+lk}" cy="-1" r="{r}" fill="none" stroke="#2A2220" stroke-width="3"/><circle cx="{x+lk}" cy="-1" r="7" fill="{INK}"/><path d="M{x-rx},{-up-2} H{x+rx} V{-up+5} H{x-rx}Z" fill="#8C6A5E" opacity=".35"/></g><circle cx="{x+lk+4}" cy="-6" r="3.8" fill="#fff"/><circle cx="{x+lk-4}" cy="4" r="1.8" fill="#fff" opacity=".8"/>'
    o += f'<path d="M{x-rx-1},4 Q{x-4},{-up-7} {x+rx+1},1" stroke="{INK}" stroke-width="5.4" fill="none" stroke-linecap="round"/>'
    return o + f'<path d="M{x-12},{lo+5} Q{x+1},{lo+9} {x+13},{lo+3}" stroke="{SKIN2}" stroke-width="3.4" fill="none" stroke-linecap="round"/>'

def eyes(e):
    o = ""
    for s in (-1, 1):
        x = s*36; by, tilt = {"happy":(-34,-3),"curious":(-45 if s > 0 else -35, -6 if s > 0 else 2),"surprised":(-49,-4),"determined":(-27,11),"glow":(-34,0),"sleepy":(-25,-4)}[e]
        # Soft, low, slightly thicker towards the nose.
        o += f'<path d="M{x-s*20},{by+3} Q{x+s*2},{by-9} {x+s*22},{by+3} Q{x+s*2},{by-2} {x-s*19},{by+8} Z" transform="rotate({s*-tilt*-1.4} {x} {by})" fill="{BROW}" stroke="{BROW}" stroke-width="2" stroke-linejoin="round"/>'
        if e == "glow": o += f'<circle cx="{x}" cy="-2" r="26" fill="{YEL}" opacity=".45"/><ellipse cx="{x}" cy="-2" rx="18" ry="16" fill="{YEL}" stroke="{INK}" stroke-width="4"/><ellipse cx="{x}" cy="-2" rx="9" ry="8" fill="#FFFDE8"/>'
        elif e == "sleepy": o += f'<path d="M{x-17},0 Q{x},11 {x+17},0 M{x+s*14},4 l{s*6},4" stroke="{INK}" stroke-width="5" fill="none" stroke-linecap="round"/>'
        else: o += eye(x, e, s)
    return o

def mouth(e):
    """The happy mouth is his real one: a small lopsided smile, pink lips and the tip of a tongue."""
    if e == "happy": return f'<path d="M-27,58 Q4,64 33,45 Q32,74 6,79 Q-18,80 -27,58 Z" fill="#7A2530"/><path d="M-20,61 Q5,66 28,51 L26,57 Q6,70 -16,65 Z" fill="#fff"/><path d="M-17,68 Q8,62 27,60 Q22,76 5,78 Q-10,78 -17,68 Z" fill="#EE7F88"/><path d="M-27,58 Q-18,81 6,80 Q32,75 33,45" stroke="{LIP}" stroke-width="7" fill="none" stroke-linecap="round"/><path d="M-27,57 Q-10,57 0,60 Q18,55 33,45" stroke="{LIP}" stroke-width="6" fill="none" stroke-linecap="round"/><path d="M-32,55 q3,4 7,4 M31,47 q5,-3 6,-8" stroke="{INK}" stroke-width="4.6" fill="none" stroke-linecap="round"/>'
    if e == "curious": return f'<ellipse cx="5" cy="66" rx="12" ry="10" fill="#7A2530" stroke="{LIP}" stroke-width="6"/><path d="M-3,72 Q5,66 13,72" stroke="#EE7F88" stroke-width="5" fill="none"/>'
    if e == "surprised": return f'<path d="M-17,62 Q1,46 19,62 Q20,88 1,88 Q-18,88 -17,62 Z" fill="#7A2530" stroke="{LIP}" stroke-width="6"/><path d="M-9,81 Q1,71 11,81 Q1,87 -9,81Z" fill="#EE7F88"/>'
    if e == "determined": return f'<path d="M-24,64 Q6,74 32,52" stroke="{INK}" stroke-width="5.4" fill="none" stroke-linecap="round"/><path d="M32,52 q5,-2 6,-8" stroke="{INK}" stroke-width="4" fill="none" stroke-linecap="round"/><path d="M-12,77 Q6,83 21,73" stroke="{LIP}" stroke-width="6" fill="none" stroke-linecap="round"/>'
    if e == "glow": return f'<path d="M-20,64 Q0,60 22,64 Q14,80 1,79 Q-13,79 -20,64Z" fill="#7A2530" stroke="{LIP}" stroke-width="6"/>'
    return f'<path d="M-14,66 Q0,74 17,63" stroke="{LIP}" stroke-width="6" fill="none" stroke-linecap="round"/>'

FACE = "M-77,-40 C-83,-8 -90,20 -87,46 C-82,80 -42,104 1,104 C44,104 82,80 87,46 C90,20 83,-8 77,-40 C74,-92 42,-114 0,-114 C-42,-114 -74,-92 -77,-40 Z"
def cheeks():
    o = ""
    for s in (-1, 1): o += f'<ellipse cx="{s*57}" cy="40" rx="27" ry="21" fill="{BLUSH}" opacity=".42"/><ellipse cx="{s*61}" cy="43" rx="17" ry="13" fill="{BLUSH}" opacity=".55"/>'
    return o
def nose(): return f'<ellipse cx="1" cy="27" rx="16" ry="10" fill="#F9A79A" opacity=".65"/><ellipse cx="3" cy="21" rx="8" ry="5" fill="#FFECDD"/><path d="M-14,28 Q-15,36 -5,35 Q2,40 9,35 Q18,35 16,27" stroke="#C67562" stroke-width="4.2" fill="none" stroke-linecap="round"/>'

def tuft(): 
    """The wispy curl that refuses to lie down."""
    w = [("M-50,-104 C-58,-122 -54,-138 -36,-146 C-14,-155 8,-148 14,-132 C6,-138 -8,-140 -18,-132 C-26,-126 -26,-114 -22,-104 Z"), ("M-28,-104 C-30,-122 -14,-134 4,-130 C16,-127 22,-118 20,-109 C12,-118 2,-119 -4,-104 Z"), ("M-60,-98 C-70,-108 -72,-120 -64,-130 C-62,-118 -54,-112 -42,-106 Z")]
    return "".join(f'<path d="{d}" fill="{HAIR}" stroke="{INK}" stroke-width="5" stroke-linejoin="round"/>' for d in w) + f'<path d="M-42,-110 Q-44,-132 -20,-141 M-20,-108 Q-14,-122 2,-124" stroke="{HAIR2}" stroke-width="5" fill="none" stroke-linecap="round"/><path d="M-30,-148 Q-22,-162 -6,-161 M10,-138 Q22,-146 32,-140" stroke="{HAIR}" stroke-width="4.5" fill="none" stroke-linecap="round"/>'

def head(e="happy", uid="h"):
    """About 200 x 270 units, centred between the eyes."""
    o = "".join(f'<path d="M{s*76},-18 C{s*96},-32 {s*112},-16 {s*108},8 C{s*106},32 {s*92},42 {s*82},32 Z" fill="{SKIN}" stroke="{INK}" stroke-width="6" stroke-linejoin="round"/><path d="M{s*87},-8 C{s*101},-14 {s*102},12 {s*88},24 Z" fill="#EE8B80"/>' for s in (-1, 1))
    o += f'<clipPath id="{uid}"><path d="{FACE}"/></clipPath><path d="{FACE}" fill="{SKIN}" stroke="{INK}" stroke-width="7"/><g clip-path="url(#{uid})"><path d="M96,-120 L96,124 L-30,124 Q64,100 66,36 Q68,-60 96,-120Z" fill="{SKIN2}" opacity=".45"/>'
    # Clippered sides: a soft fade, not a fringe.
    for s in (-1, 1): o += f'<path d="M{s*90},-120 L{s*56},-108 Q{s*66},-60 {s*66},-26 L{s*90},-14Z" fill="{HAIR2}" opacity=".34"/><path d="M{s*90},-120 L{s*62},-104 Q{s*70},-70 {s*70},-46 L{s*90},-40Z" fill="{HAIR2}" opacity=".5"/>'
    o += cheeks() + '</g>'
    # Short on top and combed across, so the hairline climbs from one temple to a high, bare forehead.
    hair = "M-79,-38 C-86,-92 -52,-122 -4,-122 C42,-123 72,-102 76,-58 C70,-74 60,-86 48,-90 Q34,-90 24,-82 L26,-90 Q8,-84 -6,-70 L-5,-80 Q-24,-72 -36,-56 L-36,-66 Q-54,-58 -66,-38 L-68,-48 Q-74,-42 -79,-38 Z"
    o += tuft() + f'<path d="{hair}" fill="{HAIR}" stroke="{INK}" stroke-width="5.6" stroke-linejoin="round"/><path d="M-62,-66 Q-48,-98 -12,-112 M-42,-76 Q-24,-100 8,-108 M-16,-82 Q4,-100 32,-106 M22,-94 Q38,-102 50,-98" stroke="{HAIR2}" stroke-width="5" fill="none" stroke-linecap="round"/><path d="M-70,-62 Q-64,-88 -46,-102" stroke="{HAIR3}" stroke-width="4" fill="none" stroke-linecap="round"/>'
    return o + eyes(e) + nose() + mouth(e)

def hero_head(e="determined", goggles=True, uid="hh"):
    """The hood leaves his cheeks, nose, smile, ears and that tuft showing; his own eyes are visible through the lenses."""
    o = "".join(f'<path d="M{s*50},-112 Q{s*54},-152 {s*80},-160 L{s*74},-182" stroke="{INK}" stroke-width="13" fill="none" stroke-linejoin="round" stroke-linecap="round"/><path d="M{s*50},-112 Q{s*54},-152 {s*80},-160 L{s*74},-182" stroke="{SIL}" stroke-width="5.5" fill="none" stroke-linejoin="round" stroke-linecap="round"/><circle cx="{s*73}" cy="-186" r="11" fill="{YEL}" stroke="{INK}" stroke-width="5"/>' for s in (-1, 1))
    o += "".join(f'<path d="M{s*78},-14 C{s*98},-28 {s*116},-12 {s*111},14 C{s*108},38 {s*94},46 {s*82},36 Z" fill="{SKIN}" stroke="{INK}" stroke-width="6" stroke-linejoin="round"/><path d="M{s*90},-2 C{s*103},-6 {s*104},16 {s*90},26 Z" fill="#EE8B80"/>' for s in (-1, 1))
    o += g(tuft(), 6, -16, 1.05); hood = "M-86,-30 C-90,-94 -56,-130 0,-130 C56,-130 90,-94 86,-30 C92,20 90,46 84,62 C72,98 38,122 0,122 C-38,122 -72,98 -84,62 C-90,46 -92,20 -86,-30 Z"
    o += f'<clipPath id="{uid}"><path d="{hood}"/></clipPath><path d="{hood}" fill="{NAVY}" stroke="{INK}" stroke-width="8"/><g clip-path="url(#{uid})"><path d="M110,-140 L110,130 L-20,130 Q80,90 74,-10 Q70,-90 20,-140Z" fill="#151B35"/><path d="M-70,-52 Q-56,-106 -14,-116" stroke="#5267b4" stroke-width="9" fill="none" stroke-linecap="round"/></g>'
    face = "M-68,0 Q-78,20 -74,46 C-68,82 -36,108 1,108 C38,108 70,82 74,46 Q78,20 68,0 Z"
    o += f'<path d="{face}" fill="{SKIN}" stroke="{INK}" stroke-width="5"/>' + g(cheeks(), 0, 8, .97) + g(nose(), 0, 4) + mouth(e)
    if goggles:
        o += f'<path d="M-90,-22 L90,-22" stroke="{INK}" stroke-width="22"/><path d="M-86,-22 L86,-22" stroke="#8d97b8" stroke-width="12"/>'
        for s in (-1, 1): o += f'<circle cx="{s*41}" cy="-20" r="41" fill="{SIL}" stroke="{INK}" stroke-width="6"/><circle cx="{s*41}" cy="-20" r="32" fill="{YEL}" stroke="{INK}" stroke-width="5"/><path d="M{s*41-24},-4 A30,30 0 0 0 {s*41+26},-6 A38,38 0 0 1 {s*41-24},-4Z" fill="#F2A72E"/><ellipse cx="{s*38}" cy="-16" rx="11.5" ry="13" fill="#6E4A22"/><ellipse cx="{s*38}" cy="-16" rx="6" ry="7.5" fill="{INK}"/><circle cx="{s*38+4}" cy="-21" r="3.6" fill="#fff"/><path d="M{s*38-15},-24 Q{s*38},-35 {s*38+15},-25" stroke="{INK}" stroke-width="4.6" fill="none" stroke-linecap="round"/><path d="M{s*41-22},-30 Q{s*41-16},-44 {s*41-4},-46" stroke="#FFFBE0" stroke-width="6" fill="none" stroke-linecap="round"/>'
    return o

def dino(k=1): return f'<g transform="scale({k})"><path d="M-34,30 Q-40,2 -22,-10 Q-26,-34 0,-36 Q28,-38 32,-22 Q32,-14 20,-13 L8,-12 L24,-6 Q20,2 6,0 Q12,18 8,30 Z" fill="#7F8C6A" stroke="{INK}" stroke-width="4" stroke-linejoin="round"/><circle cx="6" cy="-26" r="4" fill="#fff"/><circle cx="7" cy="-26" r="2" fill="{INK}"/><path d="M10,-13 l3,4 l3,-4 l3,4 l3,-4" stroke="#fff" stroke-width="2.4" fill="none"/><path d="M-22,-8 l-8,-4 l3,9 l-9,1 l5,8" stroke="{INK}" stroke-width="3" fill="{ORA}"/></g>'
def jumper(uid="j", arms=True):
    """Orange jumper bust, neck at the origin."""
    o = f'<path d="M-30,0 Q-74,8 -96,46 L-104,150 L104,150 L96,46 Q74,8 30,0 Z" fill="#FF9A3C" stroke="{INK}" stroke-width="7" stroke-linejoin="round"/><path d="M60,14 Q84,22 95,46 L103,148 L58,148 Q72,80 60,14Z" fill="#E0701F" opacity=".7"/><path d="M-36,-2 Q0,30 36,-2 L30,-14 Q0,8 -30,-14 Z" fill="#F07F22" stroke="{INK}" stroke-width="5"/>'
    return o + f'<path d="M-66,40 l24,-10 l-12,16 l26,-8" stroke="{YEL}" stroke-width="6" fill="none" stroke-linecap="round" stroke-linejoin="round"/>' + g(dino(1.35), 4, 84)

def emblem(k=1, r=-18):
    dots = "".join(f'<circle cx="{31*math.cos(i*math.pi/4+.3):.1f}" cy="{31*math.sin(i*math.pi/4+.3):.1f}" r="4.2" fill="#fff"/>' for i in range(8))
    return f'<g transform="scale({k})">{dots}<path d="M10,-21 A22,22 0 1 0 20,13 A17,17 0 1 1 10,-21Z" fill="{YEL}" stroke="{INK}" stroke-width="3" transform="rotate({r})"/></g>'
def cape(d): return f'<path d="{d}" fill="{YEL}" stroke="{INK}" stroke-width="6" stroke-linejoin="round"/>'
def shoe(x, y, r=0, flip=False): return g(f'<path d="M-16,-22 L12,-22 L14,-4 Q40,0 40,14 L-18,14 Z" fill="#fff" stroke="{INK}" stroke-width="5" stroke-linejoin="round"/><path d="M-18,14 L40,14 L40,21 L-18,21Z" fill="{ORA}" stroke="{INK}" stroke-width="4"/><path d="M0,-14 l12,-1 M1,-7 l12,-1" stroke="{INK}" stroke-width="3"/>', x, y, 1, r, flip)
def glove(x, y, r=0, k=1): return g(f'<path d="M-15,-20 L15,-20 L19,2 Q30,8 26,18 Q14,34 -4,30 Q-24,26 -22,2 Z" fill="{SIL}" stroke="{INK}" stroke-width="5" stroke-linejoin="round"/><path d="M-20,-20 L20,-20 L18,-9 L-18,-9Z" fill="#AFC0CF" stroke="{INK}" stroke-width="4"/><path d="M-4,28 L-3,14 M8,27 L8,13" stroke="{INK}" stroke-width="3.4" stroke-linecap="round"/>', x, y, k, r)
def fist(x, y, k=1): return g(f'<circle r="17" fill="{SKIN}" stroke="{INK}" stroke-width="5"/><path d="M-8,-2 v9 M0,-1 v9 M8,-2 v9" stroke="{INK}" stroke-width="3"/>', x, y, k)

def hero_figure(pose="stand", e="determined"):
    """Full figure, about 260 x 420, feet at (0, 0)."""
    body = f'<path d="M-46,-196 Q-70,-120 -48,-82 Q0,-60 48,-82 Q70,-120 46,-196 Q0,-214 -46,-196 Z" fill="{NAVY}" stroke="{INK}" stroke-width="7"/><path d="M30,-200 Q44,-140 20,-76 Q40,-74 48,-82 Q70,-120 46,-196Z" fill="#151B35"/><path d="M-56,-100 Q0,-76 56,-100 L52,-82 Q0,-58 -52,-82Z" fill="#9C6238" stroke="{INK}" stroke-width="5"/><rect x="-46" y="-98" width="15" height="24" rx="3" fill="{ORA}" stroke="{INK}" stroke-width="4"/><rect x="28" y="-98" width="17" height="20" rx="3" fill="{CYA}" stroke="{INK}" stroke-width="4"/><circle cx="0" cy="-80" r="10" fill="{SIL}" stroke="{INK}" stroke-width="4"/>' + g(emblem(.98), 0, -143)
    if pose == "stand":
        legs = limb([(-24,-78),(-34,-46),(-40,-20)], 28, NAVY) + limb([(24,-78),(34,-46),(40,-20)], 28, "#1c2650") + shoe(-42,-18,0,True) + shoe(42,-18)
        arms = limb([(-48,-180),(-92,-160),(-62,-112)], 22, NAVY) + limb([(48,-180),(92,-160),(62,-112)], 22, "#1c2650") + glove(-56,-108,60,.9) + glove(56,-108,-60,.9)
        cp = cape("M-40,-196 Q-120,-150 -150,-70 L-116,-84 L-96,-46 L-66,-74 L-40,-40 L0,-70 L40,-196Z")
    elif pose == "swing":
        legs = limb([(-18,-78),(-60,-60),(-88,-26)], 28, "#1c2650") + shoe(-94,-20,40,True) + limb([(20,-80),(70,-84),(74,-34)], 28, NAVY) + shoe(76,-26,10)
        arms = limb([(-46,-184),(-92,-176),(-118,-136)], 22, "#1c2650") + glove(-122,-128,30,.9) + limb([(44,-186),(82,-240),(92,-312)], 22, NAVY) + glove(93,-322,184,.95)
        cp = cape("M-36,-198 Q-120,-190 -196,-136 L-160,-134 L-166,-96 L-122,-112 L-112,-70 L-70,-104 L30,-196Z")
    else:  # leap
        legs = limb([(-20,-78),(-64,-92),(-104,-60)], 28, "#1c2650") + shoe(-114,-54,60,True) + limb([(20,-80),(62,-104),(48,-50)], 28, NAVY) + shoe(48,-42,-14)
        arms = limb([(-46,-184),(-86,-150),(-60,-116)], 22, "#1c2650") + glove(-54,-112,70,.9) + limb([(44,-186),(104,-196),(152,-226)], 22, NAVY) + glove(162,-232,240,1.0)
        cp = cape("M-36,-198 Q-130,-210 -208,-160 L-166,-150 L-180,-112 L-128,-122 L-120,-82 L-70,-112 L30,-196Z")
    return cp + legs + body + arms + g(hero_head(e, uid="hf"+pose), 0, -262, .82)
