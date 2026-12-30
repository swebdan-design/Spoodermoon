#!/usr/bin/env python3
"""Drives the real ROM in the headless emulator: boots it, plays it and measures it.
usage: play.py [rom] [output folder] [emulator]"""
import os, re, struct, subprocess, sys
from PIL import Image
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
K = dict(A=1, B=2, SELECT=4, START=8, RIGHT=16, LEFT=32, UP=64, DOWN=128, R=256, L=512, X=1024, Y=2048)
STATES = ["GROUND", "AIR", "SWING", "WALLRUN", "CRAWL", "ZIP"]
class Emu:
    def __init__(s, rom, out, emu, sd=None):
        s.out = out; os.makedirs(out, exist_ok=True); s.p = subprocess.Popen([emu, rom] + ([sd] if sd else []), stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
        while "ready" not in s.p.stdout.readline(): pass
        s.tel = s.find_telemetry(rom)
    def cmd(s, c): s.p.stdin.write(c + "\n"); s.p.stdin.flush(); return s.answer(re.compile("[0-9a-f]{8}( |$)" if c.startswith("peek") else "(ok|err|stopped)$"))
    def answer(s, want):                                  # the emulator core also prints notes of its own
        for l in s.p.stdout:
            if want.match(l.strip()): return l.strip()
        raise EOFError("the emulator stopped")
    def keys(s, k): return sum(K[x] for x in k.split("+") if x)
    def run(s, n, k=""): return s.cmd(f"run {n} {s.keys(k)}")
    def tap(s, k, wait=20): s.run(4, k); s.run(wait)
    def touch(s, x, y, wait=20): s.cmd(f"touch {x} {y}"); s.run(5); s.cmd("untouch"); s.run(wait)
    def shot(s, name, scale=1):
        f = os.path.join(s.out, name + ".ppm"); s.cmd("shot " + f); im = Image.open(f).convert("RGB"); os.remove(f)
        if scale > 1: im = im.resize((im.width*scale, im.height*scale), 0)
        im.save(os.path.join(s.out, name + ".png")); return im
    def find_telemetry(s, rom):
        elf = os.path.join(ROOT, "build", "SpooderMoon.elf"); nm = "/opt/wonderful/toolchain/gcc-arm-none-eabi/bin/arm-none-eabi-nm"
        for l in subprocess.run([nm, elf], capture_output=True, text=True).stdout.splitlines():
            if l.endswith(" gTelemetry"): return int(l.split()[0], 16)
    def words(s, a, n): return [int(x, 16) for x in s.cmd(f"peek {a} {n}").split()]
    def state(s):
        w = s.words(s.tel, 24); g = lambda i: struct.unpack("<i", struct.pack("<I", w[i]))[0]
        return dict(mode=w[1], frame=w[2], vblank=w[3], cpu=w[4], state=STATES[w[5]] if w[5] < 6 else w[5], pos=[round(g(6+i)/4096, 1) for i in range(3)], vel=[round(g(9+i)/4096, 1) for i in range(3)], yaw=g(12), cam=g(13), swings=w[14], chain=w[15], polys=w[16], verts=w[17], objs=w[18], mission=w[19], step=w[20])
    def to_game(s, little=False):
        s.run(240); s.tap("START", 60); s.tap("START", 60)                      # skip the comic, then pass the title
        s.tap("A", 20); 
        if not little: s.tap("DOWN", 5)
        s.tap("A", 90)
    def close(s): s.p.stdin.write("quit\n"); s.p.stdin.flush(); s.p.wait(10)
def sheet(ims, cols, path):
    w, h = ims[0].size; W = Image.new("RGB", (cols*(w+4), -(-len(ims)//cols)*(h+4)))
    for i, m in enumerate(ims): W.paste(m, (i % cols*(w+4), i//cols*(h+4)))
    W.save(path)
def steer(e, t, goal, held):
    """The same simple player as the host-side bots: aim at the goal, hold R while falling, let go while rising."""
    import math
    d = (math.atan2(goal[0]-t["pos"][0], goal[1]-t["pos"][2])*32768/(2*math.pi) - t["cam"] + 16384) % 32768 - 16384; k = ["UP"]
    if d > 900: k.append("LEFT")
    if d < -900: k.append("RIGHT")
    vy = t["vel"][1]
    if t["state"] == "SWING": r = vy < 9 and held < 14
    elif t["state"] == "GROUND": r = False
    else: r = vy < 2 and t["frame"] // 4 % 3 > 0
    if t["state"] == "GROUND" and t["frame"] // 4 % 5 == 0: k.append("A")
    if r: k.append("R")
    return "+".join(k)
if __name__ == "__main__":
    a = sys.argv[1:] + [None]*3; out = a[1] or os.path.join(ROOT, "build", "play"); e = Emu(a[0] or os.path.join(ROOT, "dist", "SpooderMoon.nds"), out, a[2] or os.environ.get("SPOODEMU", os.path.join(ROOT, "build", "spoodemu")))
    little = "--little" in sys.argv; e.to_game(little); ims = [e.shot("start")]; fr = t = e.state(); print(t); rows = []; goals = [(250,200),(100,130),(330,330),(120,400),(260,90)]; g = hold = 0; shots = {}
    for i in range(600):                                                        # 40 seconds, steering 15 times a second
        hold = hold + 1 if t["state"] == "SWING" else 0; k = steer(e, t, goals[g], hold); e.run(4, k); t = e.state(); rows.append(t)
        if abs(t["pos"][0]-goals[g][0])+abs(t["pos"][2]-goals[g][1]) < 40: g = (g+1) % len(goals)
        if i % 40 == 20: ims.append(e.shot(f"s{i}"))
        if t["state"] not in shots or (t["state"] == "SWING" and shots[t["state"]] < 6 and i % 9 == 0): shots[t["state"]] = shots.get(t["state"], 0) + 1; e.shot(t["state"].lower() + str(shots[t["state"]]))
    v = t["vblank"]-fr["vblank"]; c = sorted(r["cpu"] for r in rows)
    print(t); print(f"{v} vblanks, {t['frame']-fr['frame']} frames drawn = {60*(t['frame']-fr['frame'])/v:.1f} fps average; CPU mean {sum(c)//len(c)}%, 99th percentile {c[len(c)*99//100]}%, worst {c[-1]}% of a 60 Hz frame; polygons max {max(r['polys'] for r in rows)}, vertices max {max(r['verts'] for r in rows)}; swings {t['swings']}, best chain {max(r['chain'] for r in rows)}, mean speed {sum(sum(x*x for x in r['vel'])**.5 for r in rows)/len(rows):.1f} m/s")
    sheet(ims, 4, os.path.join(out, "sheet.png")); e.close()
