#!/usr/bin/env python3
"""Read SA1's animation scripts from SAT-R/sa2 (src/data/sa1/animations/animations.c).

An SA1 animation has variants; each variant is a script of SHOW_FRAME(duration, frame)
commands ending in END(), JUMP_BACK(n) (a loop) or CHANGE_ANIM(anim, variant).
load() returns {anim: [variant, ...]} with each variant a dict:
  frames: [(frame, duration), ...]   frame = index of the a####_f###.png sheet
  loop:   index into frames the script loops back to, or None
  next:   (anim, variant) for CHANGE_ANIM, or None
"""
import os
import re

SA2_REF = os.environ.get("SA2_REF", "")
SRC = os.path.join(SA2_REF, "src/data/sa1/animations/animations.c")

# Words each command takes, besides SHOW_FRAME (2 words: duration, frame)
WORDS = {"TILES": 3, "PALETTE": 3, "JUMP_BACK": 2, "END": 1, "PLAY_SOUND": 2, "HITBOX": 3, "TRANSLATE": 2,
         "CHANGE_ANIM": 2, "SET_PRIORITY": 2, "SET_ID": 2}
TOKEN = re.compile(r"([A-Z_0-9]+)\(([^()]*(?:\([^()]*\)[^()]*)*)\)")


def parse_script(body):
    pos, frames, starts, loop, nxt = 0, [], [], None, None
    for name, args in TOKEN.findall(body):
        a = [x.strip() for x in args.split(",")]
        if name == "SHOW_FRAME":
            starts.append(pos)
            frames.append((int(a[1], 0), int(a[0], 0)))
            pos += 2
            continue
        if name == "JUMP_BACK":
            target = pos - int(a[0], 0)
            loop = next((i for i, s in enumerate(starts) if s >= target), 0)
            break
        if name == "END":
            break
        if name == "CHANGE_ANIM":
            nxt = (int(a[0], 0), int(a[1], 0))
            break
        pos += WORDS.get(name, 2)
    return {"frames": frames, "loop": loop, "next": nxt}


def load(path=SRC):
    text = open(path).read()
    scripts = {}
    for m in re.finditer(r"const s32 (anim_\d+__v\d+_l\d+)\[\] = \{(.*?)\};", text, re.S):
        scripts[m.group(1)] = parse_script(m.group(2))
    anims = {}
    for m in re.finditer(r"const s32 \*\s*const anim_(\d+)\[\d*\] = \{(.*?)\};", text, re.S):
        names = re.findall(r"anim_\d+__v\d+_l\d+", m.group(2))
        anims[int(m.group(1))] = [scripts[n] for n in names if n in scripts]
    return anims


if __name__ == "__main__":
    import sys
    anims = load()
    for aid in map(int, sys.argv[1:]):
        for v, var in enumerate(anims.get(aid, [])):
            print(aid, "v%d" % v, " ".join("%d:%d" % fd for fd in var["frames"]), "loop", var["loop"], "next", var["next"])
