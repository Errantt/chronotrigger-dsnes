"""Reads a patched game.dat back on its own terms and shows its dialogue windows as they will be laid out.
Usage: python -I show_patch.py <original game.dat> <patched game.dat>"""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from gamedat import GameDat
from show_patch_codes import CH, WHO
a, b = GameDat(sys.argv[1]), GameDat(sys.argv[2])
W = b.data("text_glyph_widths"); words = b.blocks("text_common_words")
changed = [(s[1], s[0]) for s, t in zip(a.sections, b.sections) if s != t]
print("sections changed:", changed); assert len(a.sections) <= len(b.sections)       # the names are added at the end
bad = n = 0
for l in range(26):
    for i, (o, t) in enumerate(zip(a.blocks(f"dialogue_texts_{l:02d}"), b.blocks(f"dialogue_texts_{l:02d}"))):
        if o == t: continue
        n += 1; k = 0; x = 8; row = ""; rows = 0; out = []; assert t[-1] == 0
        def over(mark):
            global bad
            out.append(f"   {x:3} |{row}{mark}")
            if x > 241: bad += 1; out.append("   TOO WIDE")
        while True:
            c = t[k]; k += 1
            if c == 0: over(""); break
            if c == 3:
                row += f"[wait {t[k]}]" if t[k] else "[closes]"; k += 1
                if t[k-1] == 0: over(""); break
            elif 5 <= c <= 12:
                over("  >>" if c >= 11 else "  >> by itself" if c >= 9 else ""); rows = rows + 1 if c < 9 else 0
                if rows > 3: bad += 1; out.append("   TOO MANY LINES")
                x = 8 if c & 1 else 20; row = "" if c & 1 else "  "
            elif c >= 0xA0: x += W[c]; row += CH[c]
            elif c == 16: row += "[middle]"
            elif c in WHO: x += 40; row += WHO[c]
            elif 13 <= c <= 15: x += 28; row += "123"
            else: raise SystemExit(f"code {c} in {l} {i}")
        print(f"{l}:{i}"); print("\n".join(out))
print(n, "lines changed,", bad, "layout faults")
