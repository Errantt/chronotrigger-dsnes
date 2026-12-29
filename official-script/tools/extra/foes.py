"""The DS version's own enemies: what they are, their scripts, techniques, words and looks, and how their attacks look.

The program's tables are the SNES game's with more rows and wider numbers. Most of the new enemies are drawn as old ones in new
colours; the art of the others comes out of the files, cut into the sprites that the SNES game's figures are made of."""
import struct
from convert import battle_attacks, battle_enemies
from other_texts import Texts
from patch_script import CODES
from .gear import NONE, rows, section
from .items import FIRST

KINDS, OLD, NOBODY = 305, 256, 255              # NOBODY's script is that of one who is kept back; the DS version's 251 to 255 fill gaps
RECORDS, LOOT, LOOKS = 0x62868, 0x61B64, 0x58D48        # in the ARM9 part
BLOW_LOOKS, TECHNIQUE_LOOKS, SPECIAL = 0x707DC, 0x702A8, 0x7122C        # in overlay 3
TECHNIQUES, OLD_TECHNIQUES = 266, 255
TECHNIQUE_RECORDS, REACHES, STEPS = 0x19EB0, 0x19024, 0x19238           # in overlay 0
SCRIPTS_OF_TECHNIQUES, SCRIPTS_OF_BLOWS, FRAME_LISTS, COLOUR_LISTS = 0x18A24, 0x18C24, 0x18E24, 0x18824
NEW_SCRIPTS, OLD_TECHNIQUE_SCRIPTS = 0x8017, 501        # where what the SNES game has not begins; the first head of the techniques
PARTY_END, COLOURS_FROM, COLOURS_END = 0x8870, 0xEE23, 0xF200
ACTION_LENGTHS = {0: 4, 1: 4, 2: 8, 4: 1, 7: 4, 0xA: 4, 0xB: 6, 0xC: 5, 0xD: 4, 0xF: 3, 0x10: 6, 0x11: 11, 0x12: 18, 0x14: 11, 0x15: 18,
                  0x16: 14}
FIRST_ANIMATION, ANIMATIONS, POSE_PLACES, TIME_PLACES = 192, 8, 0x58470, 0x582DC
OLD_COLOURS, COLOURS = 253, 313
OWN_FIGURES = (259, *range(297, 305))           # with art of their own
STATUES = range(298, 305)
PIXELS = {(0, 0): (8, 8), (0, 1): (16, 16), (0, 2): (32, 32), (0, 3): (64, 64), (1, 0): (16, 8), (1, 1): (32, 8), (1, 2): (32, 16),
          (1, 3): (64, 32), (2, 0): (8, 16), (2, 1): (8, 32), (2, 2): (16, 32), (2, 3): (32, 64)}
SPRITES, FLIPPED = (4, 8, 12, 24), 0x4000
OWN_TILES, SETS, SET, SINGLES, LAYOUTS, OLD_SETS, SINGLE_CELLS = 192, 6, 32, 16, 32, 256, 128
ART, ACTION, OLD_ACTION, LOOK, OLD_LOOK = "4H2HBx", "2BH4B2H16B", "25B", "3H3Bx", "2BH2BBx"


def part_of(data, tag):
    at = 16
    while at < len(data):
        size = struct.unpack_from("<I", data, at + 4)[0]
        if data[at:at + 4] == tag: return data[at + 8:at + size]
        at += size
    raise SystemExit(f"a picture without {tag}")


def cells(program, name):
    """The pictures of a DS file, each {(x, y): colour}."""
    tiles, layout = (part_of(program.unpacked(name + end), tag) for end, tag in ((".NCGR", b"RAHC"), (".NCER", b"KBEC")))
    size, at = struct.unpack_from("<2I", tiles, 16); dots = tiles[at:at + size]
    count, marks, first, step = struct.unpack_from("<2H2I", layout); long = 16 if marks else 8
    out = []
    for n in range(count):
        parts, _, place = struct.unpack_from("<2HI", layout, first + long * n); picture = {}
        for k in reversed(range(parts)):
            a, b, c = struct.unpack_from("<3H", layout, first + long * count + place + 6 * k)
            top, left, tile = (a & 255) - (256 if a & 128 else 0), (b & 511) - (512 if b & 256 else 0), (c & 1023) << (step & 7)
            wide, high = PIXELS[a >> 14, b >> 14]
            for y in range(high):
                for x in range(wide):
                    byte = 32 * (tile + y // 8 * (wide // 8) + x // 8) + y % 8 * 4 + x % 8 // 2
                    colour = dots[byte] >> 4 * (x & 1) & 15 if byte < len(dots) else 0
                    if colour: picture[left + (wide - 1 - x if b >> 12 & 1 else x), top + (high - 1 - y if b >> 13 & 1 else y)] = colour
        out.append(picture)
    return out


def squares(picture, left, top):
    """Cut into squares of 16 dots from a corner on: {(column, row): the 256 colours}."""
    out = {}
    for (x, y), colour in picture.items():
        out.setdefault(((x - left) // 16, (y - top) // 16), bytearray(256))[(y - top) % 16 * 16 + (x - left) % 16] = colour
    return {k: bytes(v) for k, v in sorted(out.items(), key=lambda one: one[0][::-1])}


def across(square): return b"".join(square[16 * y:16 * y + 16][::-1] for y in range(16))
def down(square): return b"".join(square[16 * y:16 * y + 16] for y in reversed(range(16)))
def quarter(square, n): return b"".join(square[16 * (y + 8 * (n >> 1)) + 8 * (n & 1):][:8] for y in range(8))


class Foes:
    def __init__(self, game, program, items):
        self.game, self.program, self.items = game, program, items
        self.arm9, self.ov0, self.ov3 = program.arm9, program.overlay(0), program.overlay(3)
        self.looks_there = [self.arm9[LOOKS + 12 * n:][:12] for n in range(KINDS)]

    def longer(self, name, form, more, at=OLD, lang=0):
        """The section with its first `at` rows, the new ones behind them; NOBODY stays."""
        self.game.change(name, self.game.data(name, lang)[:struct.calcsize("<" + form) * at] + b"".join(struct.pack("<" + form, *row) for row in more), lang)

    # ---- what they are ----

    def records(self):
        """From 252 on; the SNES game has empty rows there. NOBODY stays as it is."""
        def put(name, size, data): self.game.change(name, b"".join(data(n) if n in range(252, 255) or n > NOBODY else self.game.data(name, 0)[size * n:][:size] for n in range(KINDS)), 0)
        put("enemy_records", 24, lambda n: self.arm9[RECORDS + 24 * n:][:24])
        def loot(n):
            experience, money, dropped, robbed, points, _ = struct.unpack_from("<4H2B", self.arm9, LOOT + 10 * n)
            return struct.pack("<4HBx", experience, money, *(self.items.number(c) if c else 0 for c in (dropped, robbed)), points)
        put("enemy_loot", 10, loot)

    def actions_of(self, data, at):
        """An action's bytes as the SNES game has them, what was a byte there and is two here, and how long it is."""
        op, long = data[at], ACTION_LENGTHS[data[at]]
        one, two = data[at:at + long], lambda k: data[at + k] | data[at + k + 1] << 8
        if op in (0, 1, 4, 7): return one, None, 0, long
        if op in (2, 0x12, 0x15): return one[:2] + one[3:-1], two(1), two(long - 2), long
        if op in (0x10, 0x16): return one[:3] + one[4:-1], two(2), two(long - 2), long
        return one[:-1], None, two(long - 2), long

    def script(self, name):
        """[his turns' parts, his answers], each part (conditions, actions) as the rows of the converter."""
        data, at, lists = self.program.file(f"PS_BIN/MonActTable/{name}.bin"), 0, []
        for _ in range(2):
            parts = []
            while data[at] != 0xFF:
                conditions, actions = [], []
                while data[at] != 0xFE:
                    c = data[at:at + 4]; at += 4; wide = None
                    if c[0] == 4: wide, c = c[1] | c[2] << 8, bytes((4, 0, 0, c[3]))
                    if c[0] == 0x1A: wide, c = c[1] | c[2] << 8, bytes((0x1A, 0, c[3], 0))
                    row = battle_enemies.condition(c); conditions.append(row if wide is None else (*row[:5], wide))
                at += 1
                while data[at] not in (0xFE, 0xFF):
                    one, number, line, long = self.actions_of(data, at); at += long
                    if one[0] == 0x16:          # one changes a figure that is no fighter's
                        pairs = [one[k:k + 2] for k in range(3, len(one) - 1, 2)]
                        known = [p for p in pairs if p[0] in battle_enemies.fighter_field.__globals__["FIELDS"]]
                        for p in pairs:
                            if p not in known: print(f"  {name}: a change of the unknown figure {p[0]:02X} is left out")
                        one = one[:3] + b"".join(known + [known[0]] * (len(pairs) - len(known))) + one[-1:]
                    kind, who, value, move, a, b, _, called, comes, *rest = battle_enemies.action(one)
                    actions.append((kind, who, value if number is None else number, move, a, b, comes, line, called, *rest))
                parts.append((conditions, actions))
                if data[at] == 0xFF: break
                at += 1
            at += 1; lists.append(parts)
            if at >= len(data): break
        return (lists + [[]])[:2]

    def scripts(self):
        g = self.game
        actions = [(k, who, number, move, a, b, comes, line, called, *rest)
                   for k, who, number, move, a, b, line, called, comes, *rest in rows(g, "script_actions", OLD_ACTION)]
        conditions, parts, heads = rows(g, "script_conditions", "5BxH"), rows(g, "script_parts", "HHBB"), rows(g, "enemy_scripts", "HBB")
        def new(n):
            empty = not self.program.file(f"PS_BIN/MonActTable/MonAct_{n:03}.bin")      # of the last statues, who do nothing
            lists, first = self.script(f"MonAct_{STATUES[0] if empty else n:03}"), len(parts)
            for one in lists:
                for own_conditions, own_actions in one:
                    parts.append((len(conditions), len(actions), len(own_conditions), len(own_actions)))
                    conditions.extend(own_conditions); actions.extend(own_actions)
            return first, len(lists[0]), len(lists[1])
        heads = heads[:252] + [new(n) for n in range(252, 255)] + heads[NOBODY:OLD] + [new(n) for n in range(OLD, KINDS)] + heads[OLD:]
        for name, form, data in (("enemy_scripts", "HBB", heads), ("script_parts", "HHBB", parts), ("script_conditions", "5BxH", conditions),
                                 ("script_actions", ACTION, actions)):
            section(g, name, struct.calcsize("<" + form), b"".join(struct.pack("<" + form, *row) for row in data))

    def techniques(self):
        new = []
        for n in range(OLD_TECHNIQUES, TECHNIQUES):
            record, step = self.ov0[TECHNIQUE_RECORDS + 20 * n:][:20], self.ov0[STEPS + 12 * n:][:12]
            if n > 255 and record[6] | record[7] << 8 != n: raise SystemExit(f"the DS version's technique {n} is not as expected")
            new.append(battle_attacks.step(step) + [record[12], record[3], *self.ov0[REACHES + 2 * n:][:2], record[2] >> 4 & 1])
        self.longer("enemy_techniques", "29B", new, OLD_TECHNIQUES)

    # ---- words ----

    def words(self, ds):
        g, names, t = self.game, [x.replace("★", "").strip() for x in ds.lines("monster")], Texts(self.game, ds, CODES)
        full, short = g.blocks("enemy_full_names"), bytearray(g.data("enemy_names"))
        for n in range(len(full), KINDS):
            text = t.code(names[n] if names[n] != "Dummy" else "")
            full.append(text + b"\0"); short += text[:11].ljust(11, b"\xFF")
        g.change_blocks("enemy_full_names", full); g.change("enemy_names", short)
        lines, speeches = t.read("mon_tec"), g.blocks("enemy_speeches")
        from other_texts import two_lines
        for n in range(len(speeches), len(lines)):
            speeches.append((t.line(lines[n]) or two_lines(t, lines[n])) if lines[n] and lines[n] != "Dummy" else b"\0")
        g.change_blocks("enemy_speeches", speeches)
        g.change("enemy_names_hidden", g.data("enemy_names_hidden").ljust(KINDS, b"\0"))
        special, known = b"", g.data("special_enemies")
        for at in range(SPECIAL, SPECIAL + 400, 4):
            row = self.ov3[at:at + 4]
            if row[:2] == b"\xFF\xFF": break
            if struct.unpack_from("<H", row)[0] > NOBODY: special += row
        g.change("special_enemies", known + special)

    # ---- looks ----

    def figures(self):
        g, there = self.game, self.looks_there
        for name in ("character_looks", "person_looks", "enemy_looks"):
            section(g, name, 10, b"".join(struct.pack("<" + LOOK, figure, colours, poses, animation, size, marks)
                                          for figure, colours, poses, animation, size, marks in rows(g, name, OLD_LOOK)))
        old = rows(g, "enemy_looks", LOOK)
        poses = {(row[1], row[6] & 3): old[n][2] for n, row in enumerate(there[:252])}
        poses.update({(n, 0): row[2] for n, row in enumerate(rows(g, "character_looks", LOOK))})
        tiles, sprites, own = g.blocks("figure_tiles", 0), g.blocks("figure_poses", 0), {}
        for n in OWN_FIGURES:
            size = there[n][6] & 3; art, sheet = self.figure(f"Chara/Chara_{263 + n:04}", SPRITES[size])
            own[n] = len(tiles), len(sprites); tiles.append(sheet); sprites.append(art)
        g.change_blocks("figure_tiles", tiles, 0); g.change_blocks("figure_poses", sprites, 0)

        looks, bodies = [], []
        for n in [252, 253, 254, *range(OLD, KINDS)]:
            row = there[n]; colours, animation = (struct.unpack_from("<H", row, at)[0] for at in (2, 4)); size = row[6]
            figure, pose = own[n] if n in own else (row[0], poses[row[1], size & 3])
            looks.append((figure, colours, pose, FIRST_ANIMATION + ANIMATIONS if n in STATUES else animation, size & 3, size & 0xFC))
            bodies.append((*struct.unpack_from("<2b", row, 7), row[9], row[10], row[11] & 7, row[11] >> 4))
        for name, form, new in (("enemy_looks", LOOK, looks), ("enemy_bodies", "2b4B", bodies)):
            size = struct.calcsize("<" + form); data = g.data(name, 0); packed = [struct.pack("<" + form, *row) for row in new]
            g.change(name, data[:size * 252] + b"".join(packed[:3]) + data[size * NOBODY:size * OLD] + b"".join(packed[3:]), 0)

        # The animations: those of the DS version are the SNES game's and eight more; and one for the statues, who have a single pose.
        at = struct.unpack_from(f"<{FIRST_ANIMATION + ANIMATIONS}H", self.arm9, POSE_PLACES)
        times = struct.unpack_from(f"<{FIRST_ANIMATION + ANIMATIONS}H", self.arm9, TIME_PLACES)
        listed, waits = self.program.file("PS_BIN/SlotAddress.bin"), self.program.file("PS_BIN/IntervalAddress.bin")
        before = g.data("figure_animation_poses", 0)
        if listed[:len(before)] != before: raise SystemExit("the DS version's animations are not as expected")
        still = 64
        new = [(at[n], ([*at, len(listed)][n + 1] - at[n]) >> 2, times[n]) for n in range(FIRST_ANIMATION, FIRST_ANIMATION + ANIMATIONS)]
        new.append((len(listed), 4 * still, len(waits)))
        self.longer("figure_animations", "3H", new, FIRST_ANIMATION)
        g.change("figure_animation_poses", listed + b"\0\xFF\0\0" * 4 * still, 0)
        g.change("figure_animation_times", waits + b"\x10\0\0\0" * still, 0)
        colours = [struct.unpack_from("<12H", self.program.file(f"Chara/ObjPlt_{n:04}.NCLR"), 42) for n in range(OLD_COLOURS, COLOURS)]
        self.longer("figure_colours", "12H", colours, OLD_COLOURS)

    def figure(self, name, count):
        """Its poses, each `count` sprites, and its tiles."""
        known, tiles, poses = {}, [], b""
        for picture in cells(self.program, name):
            if max(picture.values(), default=0) > 12: raise SystemExit(f"{name} has colours that no figure has")
            left, top = (min(at[k] for at in picture) for k in (0, 1))
            parts = squares(picture, left, top)
            if len(parts) > count: raise SystemExit(f"{name}: a pose of {len(parts)} sprites")
            for (column, row), square in parts.items():
                numbers = []
                for n in range(4):
                    tile = quarter(square, n)
                    if tile not in known: known[tile] = len(tiles); tiles.append(tile)
                    numbers.append(known[tile])
                poses += struct.pack("<2b4H", left + 16 * column, top + 16 * row, *numbers)
            blank = bytes(64)
            if blank not in known: known[blank] = len(tiles); tiles.append(blank)
            poses += struct.pack("<2b4H", 0, 0, *[known[blank]] * 4) * (count - len(parts))
        return poses, b"".join(tiles)

    # ---- how their attacks look ----

    def art(self, number):
        """An effect's pictures: six sets of tiles, and the pieces of its 32 layouts. Its last two sets are the sixteen single ones."""
        pictures = cells(self.program, f"effect/obj/ObjEffect_{number:03}")
        kept = [bytes(256)] * (SETS * SET // 4); room = iter(range(2 * SETS * SET // 3 // 4))
        for n, picture in enumerate(pictures[LAYOUTS:LAYOUTS + SINGLES]):
            kept[2 * SETS * SET // 3 // 4 + n] = squares(picture, 0, 0).get((0, 0), bytes(256))
        place = {square: n for n, square in reversed(list(enumerate(kept))) if any(square)}
        layouts = []
        for picture in pictures[:LAYOUTS]:
            layout = []
            for (column, row), square in squares(picture, 0, 0).items():
                for h in (0, 1):
                    for v in (0, 1):
                        turned = across(square) if h else square
                        turned = down(turned) if v else turned
                        if turned in place:
                            found = place[turned], h, v; break
                    else: continue
                    break
                else:
                    n = next(room, None)
                    if n is None: raise SystemExit(f"the effect {number} has too many pictures")
                    kept[n], place[square], found = square, n, (n, 0, 0)
                n, h, v = found
                layout.append((16 * column, 16 * row, OWN_TILES + n // 8 * 32 + n % 8 * 2, 0, 0, h, v))
            layouts.append(layout)
        tiles = b"".join(quarter(kept[r * 8 + c // 2], (half << 1) + (c & 1)) for r in range(SETS) for half in (0, 1) for c in range(16))
        return tiles, layouts

    def attacks(self):
        g = self.game
        names = ("weapon_looks", 3), ("party_technique_looks", 1), ("item_looks", 1), ("enemy_attack_looks", 2), ("enemy_technique_looks", 1)
        looks = {name: rows(g, name, "4H3Bx" * n) for name, n in names}
        flat = [row[7 * n:7 * n + 7] for row in looks["enemy_attack_looks"] for n in range(2)]
        blows = [self.ov3[BLOW_LOOKS + 4 * n:][:4] for n in range(2 * KINDS)]
        there = [self.ov3[TECHNIQUE_LOOKS + 5 * n:][:5] for n in range(TECHNIQUES)]
        arts, frames = {}, {}
        for row, (_, art, _, frame, *_) in zip(looks["enemy_technique_looks"] + flat, there[:OLD_TECHNIQUES + 1] + blows[:2 * 252]):
            arts.setdefault(art, (row[1], row[4], row[5])); frames.setdefault(frame, row[3])

        # ---- scripts: those of the DS version behind the others ----
        code, heads = g.data("action_scripts", 0), rows(g, "action_script_heads", "32I")
        theirs = self.program.file("PS_BIN/BattleAnimeDate/MonSeqDat.bin")
        moved = lambda at: 0xFFFFFFFF if at >= len(theirs) else at + PARTY_END if at < NEW_SCRIPTS else at - NEW_SCRIPTS + len(code)
        begun = {}
        def script(table, number):
            at = struct.unpack_from("<H", self.ov0, table + 2 * number)[0]
            if at not in begun:
                bits, place, head = theirs[at] << 24 | theirs[at + 1] << 16 | theirs[at + 2] << 8 | theirs[at + 3], at + 4, []
                for n in range(32):
                    if bits & 0x80000000 >> n: head.append(moved(struct.unpack_from("<H", theirs, place)[0])); place += 2
                    else: head.append(0xFFFFFFFF)
                begun[at] = len(heads); heads.append(tuple(head))
            return begun[at]

        # ---- lists of frames and colours ----
        bank = self.program.file("PS_BIN/YANBIN6.BIN")
        steps, sets = rows(g, "action_frames", "B2b3B"), rows(g, "action_frame_sets", "16I16B")
        def frame_list(number):
            if number not in frames:
                at, firsts, middles, count = struct.unpack_from("<H", self.ov0, FRAME_LISTS + 2 * number)[0], [len(steps)], [0] * 16, 0
                while True:                     # as the converter reads them (convert/btlgfx_actions.py)
                    picture, x, y, time = struct.unpack_from("<B2bB", bank, 0x10000 + at)
                    steps.append((picture & 0x1F, x, y, time & 0x7F, time >> 7, picture & 0xE0)); at += 4; count += 1
                    if not picture & 0xE0: continue
                    if not picture & 0x80 and picture & 0x40: middles[len(firsts) - 1] = count; count = 0; continue
                    if not picture & 0x80: middles[len(firsts) - 1] = 0
                    count = 0
                    if len(firsts) == 16: break
                    firsts.append(len(steps))
                frames[number] = len(sets); sets.append((*firsts, *middles))
            return frames[number]
        def colour_list(number):
            at = struct.unpack_from("<H", self.ov0, COLOUR_LISTS + 2 * number)[0]
            return (at - COLOURS_FROM) // 2 if COLOURS_FROM <= at < COLOURS_END else 0

        # ---- pictures ----
        pieces, layouts, tiles = rows(g, "effect_pieces", "2BH4B"), rows(g, "effect_layouts", "2H"), g.data("effect_sprite_tiles", 0)
        def pictures(number):
            if number not in arts:
                if not self.program.has(f"effect/obj/ObjEffect_{number:03}.NCGR"): raise SystemExit(f"no pictures for the effect {number}")
                nonlocal tiles
                sheet, own = self.art(number)
                first, layout_set = len(tiles) // (64 * SET), (len(layouts) - SINGLES) // LAYOUTS
                tiles += sheet
                for one in own + [[]] * (LAYOUTS - len(own)):
                    layouts.append((len(pieces), len(one))); pieces.extend(one)
                arts[number] = layout_set, first, first + 4
            return arts[number]

        def look(table, number, art, colour, frame, layer):
            layout, one, two = pictures(art) if art else (0, 0, 0)
            return script(table, number), layout, colour_list(colour), frame_list(frame), one, two, layer
        found = looks["enemy_technique_looks"][:OLD_TECHNIQUES]
        looks["enemy_technique_looks"] = found + [look(SCRIPTS_OF_TECHNIQUES, *row) for row in there[OLD_TECHNIQUES:]]
        new = [look(SCRIPTS_OF_BLOWS, *row, NONE) for row in blows]
        pairs = looks["enemy_attack_looks"]
        looks["enemy_attack_looks"] = [pairs[n] if n < 252 or n == NOBODY else new[2 * n] + new[2 * n + 1] for n in range(KINDS)]
        for name, n in names: section(g, name, 14 * n, b"".join(struct.pack("<" + ART * n, *row) for row in looks[name]))
        for name, form, data in (("action_script_heads", "32I", heads), ("action_frames", "B2b3B", steps), ("action_frame_sets", "16I16B", sets),
                                 ("effect_pieces", "2BH4B", pieces), ("effect_layouts", "2H", layouts)):
            g.change(name, b"".join(struct.pack("<" + form, *row) for row in data), 0)
        g.change("action_scripts", code + theirs[NEW_SCRIPTS:], 0); g.change("effect_sprite_tiles", tiles, 0)
        print("  effects:", len(tiles) // 2048, "sets of tiles,", len(heads), "scripts,", len(sets), "sets of frames")

    def add(self, ds):
        self.records(); self.scripts(); self.techniques(); self.words(ds); self.figures(); self.attacks()
