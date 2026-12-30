#!/usr/bin/env python3
"""Draws the comic panels, portraits and title art as SVG and rasterises them to assets/.

Replace any PNG in assets/comics, assets/portraits or assets/ui with your own art of the same size and
run `make assets`; no code changes are needed. Running this script again regenerates the originals."""
import json, math, os, random, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from alfred import *
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DEFS = f'''<defs><pattern id="ht" width="10" height="10" patternUnits="userSpaceOnUse" patternTransform="rotate(35)"><circle cx="5" cy="5" r="2.6" fill="{INK}" opacity=".34"/></pattern>
<pattern id="htl" width="12" height="12" patternUnits="userSpaceOnUse" patternTransform="rotate(35)"><circle cx="6" cy="6" r="3" fill="#fff" opacity=".22"/></pattern>
<pattern id="hty" width="14" height="14" patternUnits="userSpaceOnUse" patternTransform="rotate(35)"><circle cx="7" cy="7" r="4" fill="{ORA}" opacity=".55"/></pattern></defs>'''
def svg(w, h, body): return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="100%" height="100%">{DEFS}{body}</svg>'
def rect(x, y, w, h, f, s=0, r=0, extra=""): return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{f}" rx="{r}"' + (f' stroke="{INK}" stroke-width="{s}"' if s else "") + f' {extra}/>'
def path(d, f="none", s=5, c=INK, extra=""): return f'<path d="{d}" fill="{f}" stroke="{c}" stroke-width="{s}" stroke-linejoin="round" stroke-linecap="round" {extra}/>'
def moon(x, y, r):
    o = f'<circle cx="{x}" cy="{y}" r="{r*1.35}" fill="{YEL}" opacity=".12"/><circle cx="{x}" cy="{y}" r="{r*1.17}" fill="{YEL}" opacity=".18"/><circle cx="{x}" cy="{y}" r="{r}" fill="{YEL}" stroke="{INK}" stroke-width="6"/><path d="M{x+r*.5},{y-r*.86} A{r},{r} 0 0 1 {x-r*.5},{y+r*.86} A{r*1.25},{r*1.25} 0 0 0 {x+r*.5},{y-r*.86}Z" fill="#F0B63A" opacity=".75"/>'
    for a, b, q in ((-.4,-.35,.2),(.1,.2,.14),(-.45,.3,.11),(.25,-.5,.1),(-.05,-.05,.08)): o += f'<circle cx="{x+a*r}" cy="{y+b*r}" r="{q*r}" fill="#EDB23A"/><circle cx="{x+a*r+q*r*.15}" cy="{y+b*r+q*r*.18}" r="{q*r*.78}" fill="#F7C94A"/>'
    return o
def stars(w, h, n, seed=1):
    r = random.Random(seed); return "".join(f'<circle cx="{r.uniform(0,w):.0f}" cy="{r.uniform(0,h):.0f}" r="{r.choice([1.6,2.2,3.2])}" fill="#fff" opacity="{r.choice([.6,.9])}"/>' for _ in range(n))
def skyline(w, y, seed, col, lit, hmin, hmax, step, p=.4, ink=4):
    r = random.Random(seed); x = -10; o = ""
    while x < w:
        bw, bh = r.uniform(step*.7, step*1.3), r.uniform(hmin, hmax); o += rect(f"{x:.0f}", f"{y-bh:.0f}", f"{bw:.0f}", f"{bh+400:.0f}", col, ink)
        if r.random() < .4: o += path(f"M{x+bw/2:.0f},{y-bh:.0f} v-{r.uniform(20,50):.0f}", s=ink)
        if lit:
            q = 13
            for i in range(int((bw-14)//(q+5))):
                for j in range(int((bh+260)//(q+9))):
                    if r.random() < p: o += rect(f"{x+9+i*(q+5):.0f}", f"{y-bh+12+j*(q+9):.0f}", q-3, q, r.choice(lit))
        x += bw + r.choice([0, 0, 8])
    return o
def rays(x, y, n, R, c, op=.5): return f'<g opacity="{op}">' + "".join(f'<path d="M{x},{y} L{x+R*math.cos(2*math.pi*(i-.22)/n):.0f},{y+R*math.sin(2*math.pi*(i-.22)/n):.0f} L{x+R*math.cos(2*math.pi*(i+.22)/n):.0f},{y+R*math.sin(2*math.pi*(i+.22)/n):.0f}Z" fill="{c}"/>' for i in range(n)) + '</g>'
def sfx(t, x, y, size, fill=YEL, r=-8, st=16, anchor="middle"): return f'<text x="{x}" y="{y}" transform="rotate({r} {x} {y})" font-family="Bangers" font-size="{size}" text-anchor="{anchor}" fill="{fill}" stroke="{INK}" stroke-width="{st}" stroke-linejoin="round" paint-order="stroke" letter-spacing="2">{t}</text>'
def spider(x, y, k=1, glow=True):
    o = (f'<circle r="120" fill="{CYA}" opacity=".12"/><circle r="84" fill="{SIL}" opacity=".22"/>' if glow else "")
    for s in (-1, 1):
        for i, (a, b, c, d) in enumerate(((40,-46,78,-10),(52,-26,92,22),(50,-4,86,52),(36,14,62,70))): o += path(f"M{s*16},{-2+i*4} L{s*a},{b} L{s*c},{d}", s=11) + path(f"M{s*16},{-2+i*4} L{s*a},{b} L{s*c},{d}", s=4.5, c=SIL)
    o += f'<ellipse cy="-22" rx="36" ry="33" fill="{SIL}" stroke="{INK}" stroke-width="6"/><path d="M22,-46 A36,33 0 0 1 -18,8 Q26,0 22,-46Z" fill="#9FB3C8"/>' + g(f'<path d="M7,-15 A16,16 0 1 0 14,9 A12,12 0 1 1 7,-15Z" fill="{YEL}" stroke="{INK}" stroke-width="3"/>', -4, -26, 1, -15)
    o += f'<circle cy="16" r="25" fill="{SIL}" stroke="{INK}" stroke-width="6"/>' + "".join(f'<circle cx="{s*10}" cy="14" r="9" fill="#fff" stroke="{INK}" stroke-width="3.5"/><circle cx="{s*8}" cy="16" r="4" fill="{INK}"/>' for s in (-1, 1)) + path("M-7,30 Q0,35 7,30", s=3.5)
    return g(o, x, y, k)
def block(x, y, c, r=0, t=""): return g(rect(-22,-22,44,44,c,5,5) + (f'<text y="14" font-family="Bangers" font-size="38" text-anchor="middle" fill="#fff">{t}</text>' if t else ""), x, y, 1, r)
def rocket(x, y, r=0, k=1): return g(path("M-16,36 Q-24,-10 0,-50 Q24,-10 16,36Z", "#E8EDF6") + path("M-16,20 L-34,44 L-14,38 M16,20 L34,44 L14,38", ORA) + f'<circle cy="-6" r="9" fill="{CYA}" stroke="{INK}" stroke-width="4"/>' + path("M-9,38 L0,58 L9,38Z", YEL, 4), x, y, k, r)
def teddy(x, y, r=0, k=1): return g(f'<g fill="#B87A48" stroke="{INK}" stroke-width="5"><circle cx="-20" cy="-46" r="11"/><circle cx="20" cy="-46" r="11"/><ellipse cy="18" rx="28" ry="30"/><circle cy="-26" r="28"/><circle cx="-28" cy="8" r="11"/><circle cx="28" cy="8" r="11"/><circle cx="-17" cy="44" r="12"/><circle cx="17" cy="44" r="12"/></g><ellipse cy="-18" rx="13" ry="10" fill="#E8BE8E"/><circle cx="-10" cy="-32" r="3.6"/><circle cx="10" cy="-32" r="3.6"/><circle cy="-22" r="4"/>', x, y, k, r)
def duck(x, y, r=0, k=1): return g(path("M-34,4 Q-30,34 6,34 Q36,32 34,6 Q20,12 10,4 Q22,-34 -4,-38 Q-28,-36 -20,-8 Q-40,-14 -34,4Z", YEL) + path("M-24,-24 l-18,5 l16,6Z", ORA, 4) + '<circle cx="-10" cy="-24" r="4"/>', x, y, k, r)

def room(floor=300, wall="#8E7BB8", fl="#B5805A", w=640, h=416, window=True):
    o = rect(0,0,w,h,wall) + "".join(rect(x,0,24,floor,"#8472AE") for x in range(12,w,64)) + rect(0,floor-16,w,16,CRE,5) + rect(-10,floor,w+20,h,fl,5) + "".join(path(f"M{x},{floor} L{(x-w/2)*1.6+w/2:.0f},{h}", c="#8C5C44", s=3) for x in range(-100,w+200,62))
    if window: o += rect(w-190,40,130,130,"#1E2756",8) + moon(w-105,92,28) + stars(1,1,0) + path(f"M{w-125},40 v130 M{w-190},105 h130", s=6, c=CRE) + rect(w-204,166,158,14,CRE,5)
    return o
def suburb(w, h, hy, k=1, lit=YEL):
    H = path("M-190,0 L-190,-120 L190,-120 L190,0Z", "#F0D9B2", 7) + "".join(path(f"M-187,{-y} h374", c="#D8BC92", s=3) for y in range(16,116,16)) + path("M-226,-112 L-128,-214 L128,-214 L226,-112Z", "#C2503F", 7) + "".join(path(f"M{-206+q*18},{-130-q*20} h{412-q*36}", c="#8F3438", s=4) for q in range(4)) + path("M84,-214 v-44 h36 v44", "#A85B4B", 6)
    H += "".join(rect(x,-92,66,50,lit,6) + path(f"M{x+33},-92 v50 M{x},-67 h66", s=4) for x in (-164,98)) + rect(-28,-98,56,98,"#3F8C8A",6,3) + f'<circle cx="16" cy="-46" r="5" fill="{YEL}" stroke="{INK}" stroke-width="3"/>' + path("M-60,0 L-60,-108 M60,0 L60,-108", s=9, c=CRE) + rect(-74,-118,148,14,CRE,5)
    return rect(0,hy,w,h-hy,"#3E7D55") + path(f"M0,{hy} H{w}", s=6) + g(H, w/2, hy+34*k, k)

def panels():
    P = {}; night = lambda w,h,c1="#1B2148",c2="#6747A5": rect(0,0,w,h,c1) + rect(0,h*.34,w,h,"#2E2A66") + rect(0,h*.56,w,h,"#4A3888") + rect(0,h*.74,w,h,c2)
    t = lambda b: ("tall", svg(512,768,b)); w = lambda b: ("wide", svg(640,416,b))
    P["01"] = t(night(512,768) + stars(512,420,60) + moon(300,250,168) + skyline(512,560,3,"#3A3478",None,60,200,60,ink=4) + g(path("M-30,-20 Q-44,-110 0,-124 Q44,-110 30,-20 Q18,4 9,10 L8,220 L-8,220 L-9,10 Q-18,4 -30,-20Z", "#C9D4E6", 6) + f'<path d="M-16,-26 Q-26,-92 0,-104 Q18,-60 -16,-26Z" fill="#fff" opacity=".6"/>', 120, 430) + skyline(512,660,8,"#232A5C",[YEL,"#FFE9A0",CYA],70,240,76,.42,6) + rect(0,330,512,440,"url(#ht)"))
    P["02"] = w(night(640,416,"#28306A","#8160B8") + stars(640,200,30,4) + moon(520,90,44) + skyline(640,270,5,"#3A3478",None,20,70,46,ink=3) + suburb(640,416,316,1.02) + path("M40,330 v-40 h30 v40 M26,290 h58 v-14 h-58Z", "#C2503F", 5) + g(path("M0,0 V-90", s=14, c="#6b4a36") + f'<circle cy="-120" r="56" fill="#3E8C5B" stroke="{INK}" stroke-width="7"/><path d="M-40,-90 A56,56 0 0 0 50,-96 A70,70 0 0 1 -40,-90Z" fill="#2B6B47"/>', 590, 350, 1.1))
    kid = lambda e, uid, y=0: limb([(-60,150),(-120,200),(-20,222)],46,"#3E5C9A",6) + limb([(60,150),(120,200),(24,226)],46,"#34508A",6) + g(jumper(), 0, 40, .92) + g(head(e, uid), 0, -58+y, .98)
    P["03"] = w(room(290) + rect(60,300,520,150,"#5E9BD0",6,60) + rect(84,318,470,120,"#7FB6E2",0,50) + rocket(120,300,-12,1.3) + teddy(530,300,8,1.35) + duck(200,366,0,.9) + block(452,372,ORA,8,"A") + block(500,384,CYA,-10,"L") + block(410,392,PUR,-4,"F") + g(kid("happy","p3"), 318, 196, .98) + limb([(230,264),(206,310),(262,330)],34,"#FF9A3C",6) + limb([(404,264),(428,310),(366,330)],34,"#F08A2C",6) + fist(270,330,1.2) + fist(360,330,1.2) + rocket(316,312,90,.9))
    tbl = lambda: rect(-20,40,700,40,"#A86A3E",7) + rect(-20,80,700,22,"#7E4A2E",5) + rect(40,100,42,320,"#8F5836",7) + rect(560,100,42,320,"#8F5836",7)
    P["04"] = w(rect(0,0,640,416,"#4A3A78") + rect(0,320,640,100,"#8A5E48") + path("M0,320 H640",s=6) + path("M150,100 L110,416 L530,416 L490,100Z","#5E4A92",0) + tbl() + path("M120,80 Q170,150 210,82 Q260,160 310,82 Q370,150 420,82 Q470,150 520,82 L520,60 L120,60Z", CRE, 6) + g(jumper(), 270, 300, .9, 14) + limb([(200,340),(150,370),(120,396)],36,"#FF9A3C",6) + fist(116,400,1.3) + g(head("curious","p4"), 292, 226, .92, 16) + f'<circle cx="560" cy="380" r="110" fill="{CYA}" opacity=".25"/><circle cx="560" cy="380" r="60" fill="{SIL}" opacity=".4"/>' + rect(0,0,640,120,"url(#ht)"))
    P["05"] = w(rect(0,0,640,416,"#151B35") + rays(320,206,18,520,"#3B2F78",.8) + stars(640,416,34,9) + spider(320,206,1.75) + "".join(path(f"M{x},{y-15} L{x+4},{y-4} L{x+15},{y} L{x+4},{y+4} L{x},{y+15} L{x-4},{y+4} L{x-15},{y} L{x-4},{y-4}Z","#fff",0) for x,y in ((120,90),(520,80),(546,300),(90,310),(420,50))))
    P["06"] = w(rect(0,0,640,416,"#39306E") + rays(560,330,16,700,"#4C4092",.9) + g(jumper(), 262, 330, 1.35) + g(head("curious","p6"), 270, 214, 1.4, 7) + f'<path d="M330,150 Q370,230 330,330 Q400,250 372,130Z" fill="{CYA}" opacity=".22"/>' + limb([(430,440),(500,410),(540,372)],50,"#F08A2C",7) + f'<circle cx="548" cy="356" r="32" fill="{SKIN}" stroke="{INK}" stroke-width="7"/>' + spider(552,268,.86) + rect(0,0,640,150,"url(#ht)"))
    burst = "M320,14 L372,96 L470,30 L462,124 L604,104 L516,186 L632,240 L506,254 L566,372 L432,316 L400,408 L330,326 L236,404 L222,306 L72,368 L142,262 L10,222 L134,182 L44,84 L186,122 L190,26 L272,96Z"
    P["07"] = w(rect(0,0,640,416,INK) + path(burst, "#3A1B22", 0) + g(path(burst, ORA, 0), 48, 32, .85) + g(path(burst,"url(#hty)",0),48,32,.85) + sfx("CRUNCH!", 320, 262, 168, YEL, -8, 26))
    P["08"] = w(rect(0,0,640,416,"#2A1E50") + g(head("glow","p8"), 320, 206, 2.45) + rect(0,0,640,416,YEL,0,0,'opacity=".08"') + rect(0,0,110,416,"url(#ht)") + rect(530,0,110,416,"url(#ht)"))
    P["09"] = w(room(320) + f'<ellipse cx="320" cy="376" rx="110" ry="16" fill="{INK}" opacity=".35"/>' + "".join(f'<ellipse cx="{x}" cy="{y}" rx="{q*1.5}" ry="{q*1.4}" fill="{YEL}" opacity=".16"/>' for x,y,q in ((120,120,50),(540,250,50),(150,290,40),(500,90,36),(320,190,120))) + rocket(110,130,-30,1.25) + teddy(548,250,24,1.2) + duck(150,290,-20,1) + block(500,90,ORA,20,"A") + block(60,220,CYA,-18,"L") + block(440,340,PUR,14,"F") + block(230,70,YEL,-24,"!") + g(kid("surprised","p9"), 320, 158, .84) + limb([(246,216),(196,190),(176,146)],32,"#FF9A3C",6) + limb([(394,216),(444,190),(466,146)],32,"#F08A2C",6) + fist(174,136,1.1) + fist(468,136,1.1) + "".join(path(f"M{x},{y} v{l}", c="#fff", s=5) for x,y,l in ((110,206,24),(548,326,22),(280,356,16),(360,356,16),(230,108,16))))
    upk = limb([(-26,150),(-32,196),(-36,228)],44,"#3E5C9A",6) + limb([(26,150),(32,196),(36,228)],44,"#34508A",6) + shoe(-40,250,0,True) + shoe(40,250) + limb([(-70,74),(-130,110),(-150,40)],34,"#FF9A3C",6) + limb([(70,74),(130,110),(150,40)],34,"#F08A2C",6) + fist(-152,28,1.2) + fist(152,28,1.2) + g(jumper(), 0, 40, .84) + g(head("happy","p10"), 0, -48, .98)
    P["10"] = t(rect(0,0,512,768,"#8E7BB8") + "".join(rect(x,40,24,660,"#8472AE") for x in range(12,512,64)) + rect(-6,-6,524,52,CRE,6) + rect(-6,46,524,12,"#D9C7A6",4) + g(upk, 250, 306, 1, 180) + rect(-6,676,524,120,"#B5805A",6) + rect(-6,660,524,18,CRE,5) + g(path("M-120,0 v-96 q0,-24 24,-24 h192 q24,0 24,24 v96Z","#4F8FB8",7) + rect(-150,-70,46,90,"#5FA0CB",6,14) + rect(104,-70,46,90,"#5FA0CB",6,14) + rect(-104,-52,208,60,"#6BB0DC",6,10), 256, 676, .95) + teddy(90,646,0,.9) + duck(440,662,0,.7) + path("M420,58 v60", s=6) + path("M384,150 L402,116 L438,116 L456,150Z", YEL, 6))
    P["11"] = w(room(280,"#7D8FC0","#9C7050",640,416,False) + rect(60,250,540,34,"#A86A3E",7) + rect(90,284,36,140,"#8F5836",6) + rect(534,284,36,140,"#8F5836",6) + g(path("M-40,0 L-20,-60 L70,-60 L96,0Z",YEL,6), 470, 250) + g(f'<circle cx="-30" r="28" fill="{YEL}" stroke="{INK}" stroke-width="6"/><circle cx="32" r="28" fill="{YEL}" stroke="{INK}" stroke-width="6"/><path d="M-4,0 h8" stroke="{INK}" stroke-width="8"/>', 150, 224) + g(jumper(), 312, 178, .84) + g(head("determined","p11"), 312, 98, .8, -5) + limb([(244,220),(206,244),(250,254)],30,"#FF9A3C",6) + limb([(382,220),(420,240),(376,252)],30,"#F08A2C",6) + fist(256,246,1.05) + fist(372,244,1.05) + path("M250,236 L300,206 M250,206 L300,236", c=SIL, s=8) + g(rect(-30,-14,60,28,"#fff",5,4) + '<text y="9" font-size="24" font-family="Bangers" text-anchor="middle">GLUE</text>',560,232) + glove(90,366,-20,1.1) + glove(200,372,14,1.1) + g(rect(-54,-40,108,54,CRE,5) + g(hero_figure("stand"),0,12,.12) + '<text x="0" y="-46" font-size="24" font-family="Bangers" text-anchor="middle" fill="#fff">PLAN A</text>', 110, 90, 1.25, -6) + g(rect(-58,-40,116,54,CRE,5) + '<text y="-2" font-size="25" font-family="Bangers" text-anchor="middle">NO PLAN B</text>', 540, 96, 1.1, 5))
    P["12"] = w(rect(0,0,640,416,"#151B35") + rays(320,190,20,560,"#4A3888",.8) + g(hero_head("determined", uid="p12"), 320, 224, 1.9) + limb([(20,440),(60,300),(148,214)],52,NAVY,7) + glove(152,196,40,1.9) + limb([(620,440),(580,300),(492,214)],52,"#1c2650",7) + glove(488,196,-40,1.9) + path("M196,96 l-22,-34 M320,40 v-34 M444,96 l22,-34", c="#fff", s=8))
    roof = path("M-20,300 L120,180 L392,180 L532,300Z", "#C2503F", 8) + "".join(path(f"M{100-q*26},{200+q*24} h{312+q*52}", c="#8F3438", s=5) for q in range(5))
    P["13"] = t(night(512,768) + stars(512,400,50,6) + moon(256,250,196) + skyline(512,610,12,"#2E2A66",None,50,170,56,ink=4) + g(roof, 0, 440) + rect(0,740,512,40,"#F0D9B2",7) + g(hero_figure("stand"), 256, 632, 1.06) + rect(0,520,512,260,"url(#ht)"))
    P["14"] = t(rect(0,0,512,768,PUR) + rays(256,330,26,800,"#8160B8",1) + rect(0,0,512,768,"url(#htl)") + moon(256,300,206) + g(hero_figure("leap","happy"), 262, 500, 1.24) + skyline(512,690,21,"#151B35",[YEL,CYA],40,130,64,.4,5) + sfx("I AM", 118, 84, 76, "#fff", -8, 16) + sfx("SPOODER MOON!", 256, 648, 80, YEL, -5, 20))
    return P

def icon(kind):
    bg = {"mum":"#B8487A","dad":"#2D6E8E","lucy":PUR,"lily":"#3F9C6B","ella":ORA,"baby":"#151B35","milo":"#4A8FD0","villain":"#3B1F4E"}[kind]; o = rect(0,0,128,128,bg) + rect(0,0,128,128,"url(#htl)")
    if kind == "milo":
        o += g(path("M-38,-20 Q-60,-52 -34,-50 L-18,-34 M38,-20 Q60,-52 34,-50 L18,-34","#51586E",6) + path("M-40,-14 Q-40,-44 0,-44 Q40,-44 40,-14 Q42,20 18,40 Q0,50 -18,40 Q-42,20 -40,-14Z","#8FA3C0",6) + '<path d="M-10,-42 Q0,-10 -14,20 Q0,46 14,20 Q0,-10 10,-42Z" fill="#fff"/><path d="M14,-40 Q36,-36 38,-12 Q34,6 20,2 Q8,-20 14,-40Z" fill="#51586E"/>' + f'<circle cx="-18" cy="-8" r="7" fill="#9BE0FF" stroke="{INK}" stroke-width="4"/><circle cx="20" cy="-8" r="7" fill="#fff" stroke="{INK}" stroke-width="4"/><circle cx="-18" cy="-8" r="3"/><circle cx="20" cy="-8" r="3"/><ellipse cy="16" rx="9" ry="7"/>' + path("M0,22 v8 M-12,30 Q0,40 12,30", s=4) + path("M-6,34 Q0,52 8,34Z","#F07A80",4), 64, 66, 1.05)
        o += path("M20,104 Q64,128 108,104 L112,132 L16,132Z", YEL, 6)
    elif kind == "dad": o += path("M24,72 A40,40 0 0 1 104,72", s=16) + path("M24,72 A40,40 0 0 1 104,72", s=7, c=SIL) + rect(12,62,28,42,ORA,6,10) + rect(88,62,28,42,ORA,6,10) + path("M48,84 l6,-14 l8,32 l8,-40 l7,28 l4,-8", c=YEL, s=6)
    elif kind == "mum": o += g(rect(-13,-50,26,66,"#D9A066",6,8) + rect(-6,-64,12,16,"#8F5836",5,4) + rect(-6,14,12,16,"#8F5836",5,4), 44, 70, 1, -24) + path("M70,24 h46 v36 h-24 l-10,14 v-14 h-12Z", "#fff", 5) + '<text x="93" y="52" font-family="Bangers" font-size="30" text-anchor="middle">!</text>' + path("M66,86 q14,-14 26,0 q14,-14 24,2 q-6,20 -24,30 q-22,-10 -26,-32Z", "#FF6B7F", 5)
    elif kind == "lucy": o += f'<circle cx="56" cy="56" r="32" fill="{CYA}" stroke="{INK}" stroke-width="7"/><circle cx="56" cy="56" r="22" fill="#D8F8FF"/>' + path("M80,80 L108,108", s=20) + path("M80,80 L108,108", s=9, c=YEL) + path("M44,52 q12,-14 24,0 q-12,14 -24,0Z","#fff",4) + '<circle cx="56" cy="52" r="5"/>'
    elif kind == "lily": o += path("M50,22 h28 v26 l26,48 q4,14 -10,14 h-60 q-14,0 -10,-14 l26,-48Z", "#E8FFF4", 6) + path("M36,78 h56 l10,20 q2,8 -8,8 h-60 q-10,0 -8,-8Z", YEL, 0) + '<circle cx="54" cy="92" r="6" fill="#fff"/><circle cx="74" cy="86" r="8" fill="#fff"/><circle cx="66" cy="64" r="5" fill="#FFDC45"/>' + rect(44,16,40,10,ORA,5,3)
    elif kind == "ella": o += rect(20,34,88,60,"#26315f",7,8) + f'<circle cx="64" cy="64" r="22" fill="none" stroke="{CYA}" stroke-width="4"/><circle cx="64" cy="64" r="10" fill="none" stroke="{CYA}" stroke-width="4"/><path d="M64,64 L84,48" stroke="{YEL}" stroke-width="5"/>' + rect(44,94,40,10,SIL,5) + path("M64,34 V16 M52,16 h24", s=6)
    elif kind == "baby": o += stars(128,128,18,2) + f'<circle cx="64" cy="66" r="44" fill="{YEL}" opacity=".2"/><circle cx="64" cy="66" r="34" fill="#FFE6D0" stroke="{INK}" stroke-width="6"/><circle cx="53" cy="62" r="4.5"/><circle cx="75" cy="62" r="4.5"/>' + path("M60,34 q-2,-14 8,-12 q8,4 0,10", s=5) + f'<ellipse cx="64" cy="80" rx="12" ry="9" fill="{CYA}" stroke="{INK}" stroke-width="5"/><circle cx="64" cy="80" r="4" fill="#fff"/><ellipse cx="64" cy="66" rx="56" ry="14" fill="none" stroke="{PUR}" stroke-width="5" transform="rotate(-18 64 66)"/>'
    elif kind == "villain": o += path("M34,132 Q30,40 64,30 Q98,40 94,132Z","#CFC2A8",6) + path("M34,56 Q64,14 94,56 Q84,40 64,40 Q44,40 34,56Z","#8B8FA6",5) + f'<circle cx="50" cy="66" r="13" fill="{ORA}" stroke="{INK}" stroke-width="5"/><circle cx="79" cy="66" r="13" fill="{ORA}" stroke="{INK}" stroke-width="5"/>' + path("M46,50 l-14,-8 M82,50 l14,-8 M64,72 v20 l-8,3 M50,108 Q66,98 82,106", s=5)
    return o

def main():
    J, tmp = [], os.path.join(ROOT, "build", "svg"); os.makedirs(tmp, exist_ok=True); font = "file://" + os.path.join(ROOT, "assets/fonts/Bangers-Regular.ttf")
    import base64; b = base64.b64encode(open(font[7:], "rb").read()).decode(); css = f"@font-face{{font-family:Bangers;src:url(data:font/ttf;base64,{b})}}"
    def job(d, name, s, w, h):
        os.makedirs(os.path.join(ROOT, "assets", d), exist_ok=True); p = os.path.join(tmp, name + ".svg"); open(p, "w").write(s); J.append(dict(svg=p, png=os.path.join(ROOT, "assets", d, name + ".png"), w=w, h=h, css=css))
    for k, (kind, s) in panels().items(): job("comics", "panel" + k, s, *((256,384) if kind == "tall" else (320,208)))
    for e in ("happy","curious","surprised","determined","sleepy"): job("portraits", "alfred_" + e, svg(256,256, rect(0,0,256,256,"#3B2F78") + rays(128,120,14,300,"#5A48A0",.8) + g(jumper(),134,222,.95) + g(head(e,"q"),126,148,.9,-9)), 64, 64)
    job("ui", "hero_face", svg(180,90, rect(0,0,180,90,SKIN) + g(g(cheeks(),0,0,1.1)+g(nose(),0,-4,1.25)+g(mouth("happy"),0,-26,1.4), 90, -7)), 64, 32)
    job("ui", "hero_lens", svg(64,64, rect(0,0,64,64,YEL) + '<path d="M6,46 A30,30 0 0 0 58,46 A40,40 0 0 1 6,46Z" fill="#F2A72E"/><ellipse cx="32" cy="35" rx="11.5" ry="13" fill="#6E4A22"/><ellipse cx="32" cy="35" rx="6" ry="7.5" fill="#111116"/><circle cx="37" cy="29" r="4" fill="#fff"/><path d="M14,25 Q32,14 50,25" stroke="#111116" stroke-width="5" fill="none"/><path d="M9,22 Q14,9 26,7" stroke="#FFFBE0" stroke-width="6" fill="none"/>'), 32, 32)
    job("portraits", "spooder", svg(256,256, rect(0,0,256,256,"#51E5FF") + rays(128,130,14,300,"#8EF0FF",.9) + g(hero_head("happy",uid="q"),126,158,.85,-7)), 64, 64)
    for k in ("mum","dad","lucy","lily","ella","baby","milo","villain"): job("portraits", k, svg(128,128,icon(k)), 64, 64)
    n = rect(0,0,512,768,"#1B2148") + rect(0,150,512,620,"#2E2A66") + rect(0,300,512,470,"#4A3888")
    title = n + stars(512,380,60,3) + moon(352,186,158) + skyline(512,410,33,"#232A5C",[YEL,"#FFE9A0",CYA],50,150,70,.4,5) + path("M448,40 L486,-20", s=11) + path("M448,40 L486,-20", s=5, c=SIL) + g(hero_figure("swing","happy"), 366, 372, .98, 8)
    job("ui", "title_top", svg(512,384,title + sfx("SPOODER", 14, 268, 88, YEL, -7, 20, "start") + sfx("MOON", 40, 356, 104, "#fff", -7, 20, "start")), 256, 192)
    job("ui", "title_bottom", svg(512,384, rect(0,0,512,384,"#26315f") + rect(0,0,512,384,"url(#htl)") + rect(0,0,512,62,ORA) + path("M0,62 H512", s=7) + sfx("THE GREAT LUNAR HEIST", 256, 47, 46, "#fff", 0, 12)), 256, 192)
    job("ui", "comic_page", svg(512,384, rect(0,0,512,384,"#51408F") + rays(256,192,22,560,"#5F4DA2",1) + rect(0,0,512,384,"url(#htl)") + rect(10,10,492,364,"none",8,10)), 256, 192)
    f = os.path.join(tmp, "jobs.json"); json.dump(J, open(f, "w")); env = dict(os.environ, NODE_PATH=subprocess.run(["npm","root","-g"], capture_output=True, text=True).stdout.strip())
    subprocess.run(["node", os.path.join(os.path.dirname(os.path.abspath(__file__)), "rasterize.js"), f], check=True, env=env); print(len(J), "images")
main()
