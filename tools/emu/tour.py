#!/usr/bin/env python3
"""Visits every screen of the ROM, then restarts it to prove that progress is kept on (and only on) a card.
usage: tour.py rom output emulator [screens|save|nosave|story]"""
import shutil
from play import *
rom, out, emu, what = sys.argv[1:5]
def image():
    f = os.path.join(out, what + ".img"); open(f, "wb").truncate(64 << 20); subprocess.run(["mkfs.fat", "-F", "16", f], check=True, stdout=subprocess.DEVNULL); return f            # needs dosfstools and mtools
if what == "screens":
    e = Emu(rom, out, emu); s = []; S = lambda n: s.append(e.shot(n))
    e.run(200); e.tap("START", 60); S("title"); e.tap("START", 30); S("menu"); e.tap("DOWN", 5); e.tap("A", 15); S("gallery"); e.tap("B", 40); e.tap("DOWN", 5); e.tap("DOWN", 5); e.tap("A", 15); S("options"); e.tap("DOWN", 4); e.tap("RIGHT", 4); e.tap("B", 40)
    e.tap("A", 20); S("mode"); e.tap("DOWN", 5); e.tap("A", 100); S("play"); e.tap("SELECT", 20); S("map"); e.tap("SELECT", 10); e.run(5, "L+R"); e.run(5, "L+R+SELECT"); e.run(40); S("debug"); e.run(5, "L+R"); e.run(5, "L+R+SELECT"); e.run(20)
    e.run(50, "A"); S("charge"); e.run(20); S("moonjump"); e.tap("A", 6); S("trick"); e.touch(210, 140, 12); S("zip"); e.run(60); e.touch(210, 172, 20); S("milo"); e.tap("START", 30); S("pause"); sheet(s, 5, os.path.join(out, "tour.png")); e.close()
elif what in ("save", "nosave"):
    sd = image() if what == "save" else None; e = Emu(rom, out, emu, sd); e.run(260); e.tap("START", 60); e.shot("first"); e.tap("START", 60); a = e.shot(what + "_menu"); e.tap("A", 20); e.tap("DOWN", 5); e.tap("A", 120); e.close()
    e = Emu(rom, out, emu, sd); e.run(200); b = e.shot(what + "_second_boot"); e.close(); sheet([a, b], 2, os.path.join(out, what + ".png"))
    if sd: print(subprocess.run(["mdir", "-i", sd, "::"], capture_output=True, text=True).stdout)
elif what.startswith("issue"):                                                  # issue1..issue4: teleports to each objective to photograph it
    import time
    n = int(what[5:]) - 1; e = Emu(rom, out, emu); e.to_game(); s = []; w = e.words(e.tel, 29); seen = set(); t0 = time.time()
    if n: old = e.words(w[26], 1)[0]; e.cmd(f"poke {w[26]} {old & 0xFFFF0000 | n}"); e.cmd(f"poke {w[27]} 0"); e.run(120)
    i = 0
    while time.time() - t0 < 40 and len(s) < 12:
        i += 1; t = e.state(); goal = e.words(w[24], 3); on = e.words(w[27], 1)[0]; key = (t["mission"], t["step"], on != 0)
        if t["mission"] != n: s.append(e.shot("done")); break
        if key not in seen: seen.add(key); e.run(10); s.append(e.shot(f"{what}_{len(seen)}"))
        if n == 0 and t["step"] < 7:
            if t["step"] == 3: e.run(40, "L+LEFT")
            elif t["step"] == 1: e.run(40, "UP")
            elif t["step"] == 2: e.tap("A", 30)
            elif t["step"]: [e.run(4, steer(e, e.state(), (250,200), 0)) for _ in range(12)]
            else: e.touch(100, 160, 8)
            continue
        if i % 3 == 1:
            foes = [f for f in range(8)]; g = list(goal); g[1] = (g[1] + 4096) & 0xFFFFFFFF; [e.cmd(f"poke {w[23]+4*k} {g[k]}") for k in range(3)]
        e.touch(100, 160, 4); e.run(24); [e.run(5, k) for k in ("B", "", "Y", "")]
        if i % 6 == 5: s.append(e.shot(f"{what}_x{i}"))
    print(what, "reached", sorted(seen)); sheet(s, 6, os.path.join(out, "story.png")); e.close()
