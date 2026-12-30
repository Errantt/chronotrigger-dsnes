"""The DS version's own places, and all that add_extra.py puts in with them, as a recipe for a ready-made download's first start
(native/ct/setup/convert/restored.c, extra_build). It is put behind the script's recipe, in the same file.

  python -I extra_recipe.py <DS dump> <recipe.c> <recipe_match> <folder for its files> <plain> <official> <extra> <the same three with the other picture>

add_extra.py decides and makes it all. Here it is only looked at which bytes of the outcome stand in what the player has: the
game.dat with the DS script, its texts in this game's letters, and the files of the DS cartridge that add_extra.py reads, unpacked. Of
those files the recipe says which parts it takes, and only these are kept by the setup (ds.h, ds_extra). A picture's part
is taken as this game has pictures, a byte for each dot.
"""
import contextlib, io, re, struct, subprocess, sys
from pathlib import Path
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).parent))
sys.path.append(str(Path(__file__).resolve().parents[2] / "native/ct/tools"))
import add_extra, setup_recipe
from convert.restored import ds as ds_files, recipe
from dsmsg import DsTexts
from extra import ds_program
from gamedat import GameDat

FILE, UNPACKED, DOTS, OVERLAY, PROGRAM = range(5)       # as in ds.h
APART = 64                                              # parts that are closer to each other are one


def dots(b): return bytes(x for two in b for x in (two & 15, two >> 4))


class Noted:
    """All that add_extra.py reads of the cartridge: what is taken from, by its kind and number."""
    def __init__(self, dump): self.ds, self.parts = DsTexts(dump), {}

    def note(self, kind, number, data): self.parts.setdefault((kind, number), data); return data

    def run(self, dump, official):
        noted, read, start, overlay = self, DsTexts.read, ds_program.DsProgram.__init__, ds_program.DsProgram.overlay
        def file(it, name):
            data = noted.note(FILE, it.ds.files[name], read(it.ds, name)); return data
        def unpacked(it, name):
            kind = DOTS if re.search(r"_ncg\.bin$|\.NCGR$", name) else UNPACKED
            return noted.note(kind, it.ds.files[name], ds_program.unpack(read(it.ds, name)))
        def started(it, ds): start(it, ds); noted.note(PROGRAM, 0, it.arm9)
        P = ds_program.DsProgram
        P.file, P.unpacked, P.__init__ = file, unpacked, started
        P.overlay = lambda it, number: noted.note(OVERLAY, number, overlay(it, number))
        return add_extra.made(dump, official)


# Lists of numbers of ours, where something lies or which one it is: how long a row is, the columns, and the bytes of a number.
ROWS = {"figure_animations": (6, (0, 4), 2), "effect_layouts": (4, (0,), 2), "script_parts": (6, (0, 2), 2), "enemy_scripts": (4, (0,), 2),
        "enemy_attack_looks": (28, range(0, 28, 2), 2), "action_script_heads": (4, (0,), 4)}


def climbing(official, extra):
    """The numbers in the new part of `extra` that only go up, as where something begins: the recipe has how much each is more than the one
    before it, and restored.c adds them up. Of each list the place in the file, how many, how far apart, and of how many bytes."""
    old, was, _ = setup_recipe.places_of(official)
    new, now, _ = setup_recipe.places_of(extra)
    was, lists = {name: old[at:at + size] for _, name, at, size in was}, []
    for _, name, at, size in now:
        step, columns, width = (4, (0,), 4) if name.endswith(".starts") else ROWS.get(name, (1, (), 1))
        before, data = was.get(name, b""), new[at:at + size]
        same = next((n for n in range(0, size, step) if before[n:n + step] != data[n:n + step]), size)
        first = max(same, step)
        if first < size: lists += [(at + first + column, (size - first) // step, step, width) for column in columns]
    return lists


def as_steps(data, lists):
    """`data` with those numbers as what is more each time."""
    out = bytearray(data)
    for at, count, step, width in lists:
        for place in range(at, at + count * step, step):
            here, last = (int.from_bytes(data[p:p + width], "little") for p in (place, place - step))
            out[place:place + width] = (here - last & (1 << 8 * width) - 1).to_bytes(width, "little")
    return bytes(out)


def main(dump, recipe_c, match, folder, plain, official, extra, plain_2, official_2, extra_2):
    folder = Path(folder)
    noted = Noted(dump)
    with contextlib.redirect_stdout(io.StringIO()): again = noted.run(dump, official)
    if again != Path(extra).read_bytes(): raise SystemExit("add_extra.py makes another file than the one given")
    lists = climbing(official, extra)
    if lists != climbing(official_2, extra_2): raise SystemExit("the two have not their lists in the same places")
    again = as_steps(again, lists)
    (folder / "given.bin").write_bytes(again); (folder / "given-2.bin").write_bytes(as_steps(Path(extra_2).read_bytes(), lists))
    ds_files.DsCartridge.__init__.__defaults__ = (dump,)
    def letters(plain):
        dat = GameDat(plain); words = dat.blocks("text_common_words")
        return b"".join(bytes(recipe.spelled(t, words)) for name in setup_recipe.LISTS for t in dat.blocks(name)) \
            + bytes(recipe.ds_texts(ds_files.DsCartridge()))
    texts = letters(plain)
    if texts != letters(plain_2): raise SystemExit("the texts of the two are not the same")
    base, base_2 = Path(official).read_bytes() + texts, Path(official_2).read_bytes() + texts

    def steps_from(parts):
        own = b"".join(dots(d) if kind == DOTS else d for kind, _, _, d in parts)
        (folder / "source.bin").write_bytes(base + own); (folder / "source-2.bin").write_bytes(base_2 + own)
        ran = subprocess.run([Path(match).resolve(), folder / "source.bin", folder / "given.bin", folder / "source-2.bin", folder / "given-2.bin", folder / "steps.bin"], capture_output=True, text=True)
        if ran.returncode: raise SystemExit(ran.stderr)
        return (folder / "steps.bin").read_bytes(), ran.stdout.split(), base + own

    # first with whole files, to see which parts of them are wanted
    whole = [(kind, number, 0, data) for (kind, number), data in sorted(noted.parts.items())]
    steps, _, source = steps_from(whole)
    taken, at = bytearray(len(source)), 0
    for place, n in setup_places(steps, len(again)):
        if place < len(source): taken[place:place + n] = b"\1" * n
    parts, at = [], len(base)
    for kind, number, _, data in whole:
        each = 2 if kind == DOTS else 1
        used = taken[at:at + each * len(data)]; at += len(used)
        for run in re.finditer(rb"\x01(?:\x00{0,%d}\x01)*" % (APART * each), used):
            a, b = run.start() // each, -(-run.end() // each)
            parts.append((kind, number, a, data[a:b]))
    steps, (written, longest), source = steps_from(parts)
    if played(steps, source, len(again)) != again: raise SystemExit("the recipe does not give the same file")
    recipe_bytes = struct.pack("<II", len(again), len(lists)) + b"".join(struct.pack("<4I", *x) for x in lists) + steps
    with open(recipe_c, "a", newline="\n") as f:
        f.write("\n/* made by official-script/tools/extra_recipe.py */\nconst DsPart ds_extra_parts[] = {\n")
        for kind, number, a, d in parts: f.write(f"{{{kind},{number},{a},{len(d)}}},\n")
        f.write("};\nconst size_t ds_extra_count = COUNT(ds_extra_parts);\nconst u8 extra_recipe[] = {\n")
        for at in range(0, len(recipe_bytes), 32): f.write(",".join(map(str, recipe_bytes[at:at + 32])) + ",\n")
        f.write("};\nconst size_t extra_recipe_bytes = sizeof extra_recipe;\n")
    print(f"the extra content's recipe: {len(recipe_bytes)} bytes, of them {written} written out, the longest {longest}; "
          f"{len(parts)} parts of the DS cartridge, {sum(len(d) for *_, d in parts)} bytes")


def numbers(steps):
    at = 0
    while at < len(steps):
        n = by = 0
        while True:
            one = steps[at]; at += 1; n |= (one & 127) << by; by += 7
            if one < 128: break
        skip = yield n, at
        if skip: at += skip; yield


def setup_places(steps, size):
    """Of each run that is taken where it is from, and how long."""
    it, done = numbers(steps), 0
    for n, at in it:
        if n & 1: yield next(it)[0], n >> 1
        else: it.send(n >> 1)
        done += n >> 1
    if done != size: raise SystemExit("the steps do not give as many bytes as there should be")


def played(steps, source, size):
    """What restored.c makes of them."""
    out, it = bytearray(), numbers(steps)
    for n, at in it:
        n, taken = n >> 1, n & 1
        if not taken: out += steps[at:at + n]; it.send(n); continue
        place = next(it)[0]
        if place < len(source): out += source[place:place + n]
        else:
            place -= len(source)
            while n: some = out[place:place + n]; out += some; n -= len(some); place += len(some)
    return bytes(out) if len(out) == size else None


if __name__ == "__main__":
    if len(sys.argv) != 11: sys.exit(__doc__)
    main(*sys.argv[1:])
