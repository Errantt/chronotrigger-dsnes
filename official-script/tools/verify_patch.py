"""Compares a patched game.dat with the official text word by word, on its own decoder, and checks choices, pauses and touch padding.
Usage: python -I verify_patch.py <DS dump> <original game.dat> <patched game.dat>"""
import json, re, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from dsmsg import DsTexts
from gamedat import GameDat
from hand_fixes import FIXES, CHOICES, TOUCH_BYTES
from patch_script import FILES, official_texts
from show_patch_codes import CH, WHO
ds, a, b = DsTexts(sys.argv[1]), GameDat(sys.argv[2]), GameDat(sys.argv[3])
sys.path.append(str(Path(__file__).resolve().parents[2] / "native/ct/tools"))
from convert import field_scripts as F
layout = dict(CHOICES)                       # where the new file's own scripts have the answers
for x in b.blocks("place_scripts"):
    if not x: continue
    s = x[1:]; at = F.commands_of(s, x[0]); own = [s[k + 1] for k in at if s[k] == F.SET_TEXT]
    for k in at:
        if s[k] in (0xC0, 0xC3, 0xC4): layout[f"{own[0]}:{s[k+1]}"] = [s[k + 2] >> 2 & 3, s[k + 2] & 3]
assert set(layout) >= set(json.loads(Path(__file__).with_name("layout.json").read_text())["choices"])
def pages(t):
    """[[(line text)]], and the pauses; what follows a 3 00 is not shown"""
    out, waits, k = [[""]], [], 0
    while t[k]:
        c = t[k]; k += 1
        if c == 3:
            waits.append(t[k]); k += 1
            if not t[k-1]: break
        elif 5 <= c <= 8: out[-1].append("")
        elif 9 <= c <= 12: out.append([""])
        elif c == 0xEF: out[-1][-1] += " "
        elif c == 16: pass                        # the line stands in the middle
        elif c in WHO: out[-1][-1] += "{%s}" % WHO[c]
        elif 13 <= c <= 15: out[-1][-1] += "{n}"
        else: out[-1][-1] += CH.get(c, "#")      # the common words of the SNES text
    return out, waits
TAG = {"NAME_CRO": "Crono", "NAME_MAR": "Marle", "NAME_LUC": "Lucca", "NAME_ROB": "Robo", "NAME_FRO": "Frog", "NAME_AYL": "Ayla", "NAME_MAG": "Magus",
       "NICK_CRO": "Crono", "NAME_PT1": "(1st)", "NAME_PT2": "(2nd)", "NAME_PT3": "(3rd)", "NAME_ITM": "(item)", "NAME_SIL": "Epoch"}
def plain(t):
    t = t.split("<AUTO_END>")[0]
    t = re.sub(r"<WAIT>\w+</WAIT>", "", t); t = re.sub(r"<(\w+)>", lambda m: "{%s}" % TAG[m[1]] if m[1] in TAG else "{n}" if m[1] == "NUMBER" else " " if m[1] in ("PAGE", "AUTO_PAGE") else "", t)
    t = re.sub(r"<[^>]*>", "", t).replace("...", "…").replace("*", "-").replace(";", ",").replace('"', "")
    return "".join(t.replace("\\", " ").split())
bad = done = 0; expected = []
official = official_texts(ds)
for l, f in enumerate(FILES):
    s = official[l]
    A, B = a.blocks(f"dialogue_texts_{l:02d}"), b.blocks(f"dialogue_texts_{l:02d}")
    assert len(A) == len(B)
    for n in range(len(A)):
        key = f"{l}:{n}"
        if not s[n]:
            if A[n] != B[n]: bad += 1; print(key, "blank in the DS version but changed")
            continue
        done += 1; got, waits = pages(B[n]); say = lambda *x: print(key, *x)
        text = "".join("".join("".join(p) for p in got).replace("“", "").replace("”", "").split())
        if text != plain(s[n]):
            if key in FIXES: expected.append(key)
            else: bad += 1; say("words differ\n ", text, "\n ", plain(s[n]))
        if key in layout:
            head, last = layout[key]; p = got[-1]
            more = p[last+1:]                        # what is said about the last answer below it
            if len(p) <= last or len(p) > 4 or any(not x.startswith(" " * 12) for x in more) or any(not x.startswith(" " * 6) or x[6:7] in ("", " ") for x in p[head:last+1]): bad += 1; say("answers not at", head, last, p)
        was = pages(A[n])[1]
        if (0 in was) != (0 in waits): bad += 1; say("closes by itself:", 0 in was, "->", 0 in waits)
        if len(B[n]) < TOUCH_BYTES.get(key, 0): bad += 1; say("shorter than the touch table needs")
print(done, "lines compared,", bad, "faults;", len(expected), "differ because of hand_fixes.py:", " ".join(expected))
