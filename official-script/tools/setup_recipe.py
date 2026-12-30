"""The DS version's script as a recipe for a ready-made download's first start (native/ct/setup/convert/restored.c, official_build).

  python -I setup_recipe.py <DS dump> <original game.dat> <game.dat of patch_script.py> <recipe.c>

A download has no game data in it. It has this: which bytes to take from where in the player's own copies, and between them the
few that stand in neither (numbers, letters we drew, a word here and there). No run of five bytes or more that is found in what
is taken from is written out.
"""
import struct, sys
from pathlib import Path
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).parent))
sys.path.append(str(Path(__file__).resolve().parents[2] / "native/ct/tools"))
from convert.restored import ds, recipe
from gamedat import ALIGN, ENGLISH, NAME, GameDat

SHORTEST, MOST_PLACES = 5, 3000
LISTS = [f"dialogue_texts_{n:02d}" for n in range(26)]


def places_of(path):
    """Each section's language, name, bytes, and where it lies in the file."""
    b = Path(path).read_bytes()
    n = struct.unpack_from("<I", b, 16)[0]
    out = []
    for i in range(n):
        name, lang, _, _, at, size = struct.unpack_from(f"<{NAME}s5I", b, 24 + i * (NAME + 20))
        out.append((lang, name.rstrip(b"\0").decode(), at, size))
    return b, out, min(at for _, _, at, _ in out)


class Finder:
    """The longest run of `data` that goes on with what is wanted; only what lies in `ranges` is looked up."""
    def __init__(self, data, ranges):
        self.data, self.places = data, {}
        for a, e in ranges:
            for at in range(a, e - SHORTEST + 1): self.places.setdefault(data[at:at + SHORTEST], []).append(at)

    def run(self, wanted, at, place):
        n = 0
        while at + n < len(wanted) and place + n < len(self.data) and self.data[place + n] == wanted[at + n]: n += 1
        return n

    def longest(self, wanted, at, first=None):
        best = 0, 0
        for place in ([first] if first is not None and 0 <= first < len(self.data) else []) + self.places.get(wanted[at:at + SHORTEST], [])[:MOST_PLACES]:
            if best[0] and self.data[place + best[0]:place + best[0] + 1] != wanted[at + best[0]:at + best[0] + 1]: continue
            n = self.run(wanted, at, place)
            if n >= SHORTEST and n > best[0]: best = n, place
            if at + n == len(wanted): break
        return best


class Recipe:
    def __init__(self, data): self.data, self.out, self.own, self.waiting = data, bytearray(), [], bytearray()

    def flush(self):
        if self.waiting:
            self.out += recipe.number(len(self.waiting) * 2) + self.waiting; self.own.append(bytes(self.waiting)); self.waiting = bytearray()

    def take(self, place, n): self.flush(); self.out += recipe.number(n * 2 + 1) + recipe.number(place)

    def make(self, wanted, finder, start=None):
        """`start`: where the same section lies in the original, to go on beside it after a difference."""
        at, ahead = 0, start
        while at < len(wanted):
            n, place = finder.longest(wanted, at, None if ahead is None else ahead + at)
            if n: self.take(place, n); at += n
            else: self.waiting.append(wanted[at]); at += 1


def played(steps, source, size):
    """What restored.c makes of the steps."""
    out, at = bytearray(), 0
    def number():
        nonlocal at
        n = by = 0
        while True:
            one = steps[at]; at += 1; n |= (one & 127) << by; by += 7
            if one < 128: return n
    while len(out) < size:
        step = number(); n = step >> 1
        if step & 1: place = number(); out += source[place:place + n]
        else: out += steps[at:at + n]; at += n
    return bytes(out)


def main(dump, original, official, target):
    old, was, first_old = places_of(original)
    new, now, first = places_of(official)
    dat = GameDat(original)
    words = dat.blocks("text_common_words")
    spelled = b"".join(bytes(recipe.spelled(t, words)) for name in LISTS for t in dat.blocks(name))
    ds.DsCartridge.__init__.__defaults__ = (dump,)
    source = old + spelled + bytes(recipe.ds_texts(ds.DsCartridge()))
    by_name = {}
    for lang, name, at, size in was: by_name.setdefault(name, []).append((at, size, lang))
    by_bytes = {old[at:at + size]: at for _, _, at, size in was if size}
    changed = [s for s in now if s[3] and new[s[2]:s[2] + s[3]] not in by_bytes]
    small = [(at, at + size) for _, name, _, _ in changed for at, size, lang in by_name.get(name, ()) if lang <= ENGLISH]
    texts = Finder(source, sorted(set(small)) + [(len(old), len(source))])
    table = Finder(source, [(0, first_old)])
    r, lists, given = Recipe(source), [], bytearray(new)
    for _, name, at, size in changed:           # where texts begin: given as their lengths, which restored.c adds up
        if name.endswith(".starts"):
            numbers = struct.unpack(f"<{size // 4}I", new[at:at + size]); lists.append((at, size // 4))
            struct.pack_into(f"<{size // 4}I", given, at, numbers[0], *(b - a for a, b in zip(numbers, numbers[1:])))
    r.make(new[:first], table)
    at_end = first
    for lang, name, at, size in now:                # the sections lie one behind the other, in the table's order
        if at != at_end: raise SystemExit(f"{name}: not where it should be")
        data = new[at:at + size]
        if data in by_bytes: r.take(by_bytes[data], size) if size else None
        else:
            own = [x for x in by_name.get(name, ()) if x[2] <= ENGLISH]
            r.make(bytes(given[at:at + size]), texts, own[0][0] if own else None)
        r.waiting += bytes(-size % ALIGN); at_end = at + size + -size % ALIGN
        if any(new[at + size:at_end]): raise SystemExit(f"{name}: no zeros behind it")
    r.flush()
    if at_end != len(new) or played(r.out, source, len(new)) != given: raise SystemExit("the recipe does not give the same file")
    out = struct.pack("<II", len(new), len(lists)) + b"".join(struct.pack("<II", *x) for x in lists) + bytes(r.out)
    with open(target, "w", newline="\n") as f:
        f.write('/* made by official-script/tools/setup_recipe.py */\n#include "restored.h"\n\nconst u8 official_recipe[] = {\n')
        for at in range(0, len(out), 32): f.write(",".join(map(str, out[at:at + 32])) + ",\n")
        f.write("};\nconst size_t official_recipe_bytes = sizeof official_recipe;\n")
    print(f"{target}: {len(out)} bytes, of them {sum(map(len, r.own))} written out, the longest {max(map(len, r.own))}; {len(changed)} sections changed or new")
    return r.own


if __name__ == "__main__":
    if len(sys.argv) != 5: sys.exit(__doc__)
    main(*sys.argv[1:])
