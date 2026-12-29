"""Writes layout.json: where the event scripts put each choice's answers, and which lines the opening scene uses.
Numbers only, no text. Usage: python -I make_layout.py <chronotrigger>/native/ct/tools <game.dat>   (needs a clone of the port)"""
import json, sys
from pathlib import Path
sys.dont_write_bytecode = True
sys.path[:0] = [str(Path(__file__).parent), sys.argv[1]]
from gamedat import GameDat
from convert import field_scripts as F

HOUSE = (323, 324)              # the scripts of the two floors of Crono's house
WAKING = [(6, 0), (6, 5), (6, 214)]   # what is said while the screen is still dark (script 361)
choices, lines = {}, set(WAKING)
for n, b in enumerate(GameDat(sys.argv[2]).blocks("place_scripts")):
    if not b: continue
    s = b[1:]; at = sorted(F.commands_of(s, b[0])); own = [s[a + 1] for a in at if s[a] == F.SET_TEXT]
    for a in at:
        if s[a] in (0xC0, 0xC3, 0xC4): choices[f"{own[0]}:{s[a+1]}"] = [s[a + 2] >> 2 & 3, s[a + 2] & 3]
        if n in HOUSE and s[a] in (0xBB, 0xC0, 0xC1, 0xC2, 0xC3, 0xC4): lines.add((own[0], s[a + 1]))
Path(__file__).with_name("layout.json").write_text(json.dumps({"choices": choices, "opening": sorted(lines)}))
print(len(choices), "choices,", len(lines), "opening lines")
