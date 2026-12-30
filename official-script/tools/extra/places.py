"""The DS version's own places, from number 512 on, in the form of the port's tables (src/data/field_places_tables.h)."""
import struct
from convert.field_places import Layouts
from convert.pictures import cells
from extra.scripts import answers_moved, check_answers, choices, converted

OLD, PLACES, WORLDS = 512, 669, range(0x1F0, 0x200)
NOTHING, NO_SCRIPT = 0xFF, 512
RECORDS = 0x59E04                               # in the ARM9 part; the others lie in overlay 4, the field's
CHESTS, CHEST_OF, SHEET_SETS, EXITS, EXIT_OF = 0x1FE9C, 0x1F424, 0x1EF4C, 0x203F8, 0x1F960
COLOUR_MOVES, COLOUR_MOVE_OF = 0x57948, 0x1E850
SHEET_TILES, SETS, OLD_SETS = 128, 71, 64
OLD_COLOURS, LAST_COLOURS = 89, 115                                          # palettes that the SNES game has
TILE, HEAD = 64, 8
WINDOW_TILES, MORE_TILES = 0x3FC, 1024 + 8192     # from the one on the numbers belong to the dialogue window; the port has these at the other

# Old places whose scripts lead to the new ones in the DS version. They have its scripts here, behind all others: the End of Time and the Epoch.
CHANGED = {0x1D0: 0x11B, 0x1DD: 0x128}


def dots(data):
    """The DS version's tiles, two dots a byte, as a byte a dot."""
    return bytes(x for b in data for x in (b & 15, b >> 4))


def picture(program, number):
    name = f"Map/Bg/Bg_{number:04d}_ncg.bin"
    return dots(program.unpacked(name)[HEAD:]) if program.has(name) else None


def mixed(main, sub, mixing):
    """How the layers are mixed, as the SNES does it. The DS version mixes a layer with what lies behind it. Where that is layer 3 over all the
    others it has the two sides the other way round (so it changed the SNES game's own layouts); and a layer is never mixed with itself."""
    everything, layer_3, half = 0x13, 4, 0x40
    if (main, sub) == (layer_3, everything): return everything, layer_3, everything | mixing & half
    if (main, sub, mixing) == (everything, 6, 2): return main, layer_3, mixing
    return main, sub, mixing


class Places:
    def __init__(self, game, program, items):
        self.game, self.program, self.items = game, program, items
        self.field, self.pictures = program.overlay(4), {NOTHING: bytes(SHEET_TILES * TILE)}
        self.records = [struct.unpack_from("<BBH4B6H", program.arm9, RECORDS + 20 * n) for n in range(PLACES)]

    def add(self):
        self.add_records(); self.add_layouts(); self.add_tiles(); self.add_colours(); self.add_exits(); self.add_chests()

    def extend(self, name, more): self.game.change(name, self.game.data(name, 0) + more, 0)
    def extend_blocks(self, name, more): self.game.change_blocks(name, self.game.blocks(name, 0) + more, 0)

    def add_records(self):
        """A record also says now which colours move and whose tiles, as these places have map tiles of their own."""
        old, rows, self.redrawn = self.game.data("place_records", 0), [], {}
        self.layouts, self.chips, self.rows = [], [], []       # chips: tile sets, each with where its high rows of colours go
        for n in range(OLD):
            song, tiles, over, colours, layout, script, *limits = struct.unpack_from("<4B2H5B", old, n * 14)
            rows.append((song, tiles, over, colours, layout, script, *limits, colours, tiles, tiles if tiles == NOTHING else tiles % 64))
        first_layout = len(self.game.data("place_layouts", 0)) // 36
        for record in self.records[OLD:]:
            song, sheets, chip, over, colours, moves, _, layout, own, script, _, low, high = record
            if layout not in self.layouts and layout >= first_layout: self.layouts.append(layout)
            moved, drawn = self.high_rows(sheets, chip, colours, layout)
            if drawn: self.redrawn[len(rows)] = drawn
            chip_number, chip = chip, (chip, tuple(sorted(moved.items())), tuple(sorted((cell, tile | row << 12) for cell, (tile, row, _) in drawn.items())))
            if chip not in self.chips: self.chips.append(chip)
            if moved:
                if (colours, moves, chip[1]) not in self.rows: self.rows.append((colours, moves, chip[1]))
                colours = moves = LAST_COLOURS + 1 + self.rows.index((colours, moves, chip[1]))
            layout = first_layout + self.layouts.index(layout) if layout in self.layouts else layout
            rows.append((song, sheets, self.over_set(chip_number, over), colours, layout, script, low & 0x7F, high & 0xFF, low >> 8, high >> 8,
                         low >> 7 & 1, moves, OLD_SETS + self.chips.index(chip), own if own < OLD_SETS else NOTHING))
        self.replace("place_records", b"".join(struct.pack("<4B2H6BHBx", *r) for r in rows), 20 - 2)

    def over_set(self, chip, over):
        """Layer 3: its tiles, and how map tiles are made of them, have one number in the port. Five places have tiles of one with the map tiles
        of another; these get a number for the two together. Number 135, which one place has, is of no such tiles: it has no layer 3."""
        name = f"PS_BIN/ChipTable/ChipTableBg3_{chip:04d}.dat"
        if over >= 0x80 or not self.program.has(name): return NOTHING if over >= 0x80 else over
        b, sets, sheets = self.program.file(name), self.game.blocks("place_over_sets", 0), self.game.blocks("over_sheets", 0)
        cells = b"".join(struct.pack("<H4B", (word := b[at] | b[at + 1] << 8) & 0x3FF, word >> 12 & 7, b[at + 2] & 1, word >> 10 & 1, word >> 11 & 1)
                         for at in range(0, len(b), 3))
        plain = lambda c: [c[at] | c[at + 1] << 8 | c[at + 4] << 16 | c[at + 5] << 17 for at in range(0, len(c), 6)]
        for number, there in enumerate(sets):
            if there and plain(there) == plain(cells) and sheets[number] == sheets[over]: return number
        number = next(n for n in range(19, len(sets)) if not sets[n] and not sheets[n])
        sets[number], sheets[number] = cells, sheets[over]
        self.game.change_blocks("place_over_sets", sets, 0); self.game.change_blocks("over_sheets", sheets, 0)
        print("  layer 3 number", number, "is", over, "with the map tiles of its own")
        return number

    def tiles_of(self, sheets):
        """All tiles of a set of the DS version, as it counts them."""
        out = b""
        row = self.field[SHEET_SETS + 8 * sheets:SHEET_SETS + 8 * sheets + 8]
        for number in row[:6] + row[7:]:
            if number not in self.pictures: self.pictures[number] = (picture(self.program, number) or b"")[:SHEET_TILES * TILE].ljust(SHEET_TILES * TILE, b"\0")
            out += self.pictures[number]
        return out

    def high_rows(self, sheets, chip, colours, layout):
        """The DS version has ten palettes for a place's ground where the SNES and the port have seven. What the place shows with one of the last
        three gets one that it does not use: {its row: the row}. Where none is left, those few tiles are drawn anew with the colours of the row
        that comes nearest: {cell: (tile, row, picture)}."""
        name = f"PS_BIN/ChipTable/ChipTable_{chip:04d}.dat"
        if not self.program.has(name): return {}, {}
        chips = self.program.file(name)
        word = lambda cell: chips[3 * cell] | chips[3 * cell + 1] << 8
        if all(word(cell) >> 12 < 8 for cell in range(2048)): return {}, {}
        tiles, map_ = self.tiles_of(sheets), Layouts()
        map_.add(self.program.file(f"PS_BIN/MapTable/MapTable_{layout:04d}.dat")); r = map_.rows[0]
        shown = {t * 4 + q for at, w, h in ((r[0], r[4], r[5]), (r[1], r[6], r[7])) for t in map_.tiles[at:at + w * h] for q in range(4)}
        dots_of = lambda cell: tiles[TILE * (word(cell) & 0x3FF):][:TILE]
        used = {row: set() for row in range(11)}
        for cell in shown: used[word(cell) >> 12] |= set(dots_of(cell)) - {0}
        moved, drawn, left = {}, {}, []
        for row in sorted((8, 9, 10), key=lambda row: -len(used[row])):
            if not used[row]: continue
            free = [low for low in range(7, 0, -1) if not used[low]]
            if free: moved[row] = free[0]; used[free[0]] = used[row]
            else: left.append(row)
        if not left: return moved, drawn
        data = self.program.unpacked(f"Map/Bg/BgPlt_{colours:04d}_ncl.bin")[HEAD:]
        def colour(row, dot): value = struct.unpack_from("<H", data, 32 * row + 2 * dot)[0]; return value & 31, value >> 5 & 31, value >> 10 & 31
        source = {low: row for row, low in moved.items()}
        def nearest(row, low): 
            return {0: (0, 0)} | {dot: min((sum((a - b) ** 2 for a, b in zip(colour(row, dot), colour(source.get(low, low), other))), other)
                                           for other in range(1, 16)) for dot in range(1, 16)}
        taken = {word(cell) & 0x3FF for cell in range(2048)}
        spare = [n for n in range(5 * SHEET_TILES) if n not in taken]
        spare = max(([n for n in spare if n // SHEET_TILES == sheet] for sheet in range(5)), key=len)
        for row in left:
            cells = [cell for cell in sorted(shown) if word(cell) >> 12 == row]
            low = min(range(1, 8), key=lambda low: sum(nearest(row, low)[dot][0] for cell in cells for dot in dots_of(cell)))
            for cell in cells: drawn[cell] = spare.pop(0), low, bytes(nearest(row, low)[dot][1] for dot in dots_of(cell))
        return moved, drawn

    def replace(self, name, data, element):
        """A section with elements of another size."""
        s = self.game._find(name, 0); s[2], s[3], s[4] = element, len(data) // element, data

    def add_layouts(self):
        game, new = self.game, Layouts()
        kinds = game.data("ground_kinds", 0)
        new.kinds = {kinds[at:at + 12]: at // 12 for at in range(0, len(kinds), 12)}
        for number in self.layouts: new.add(self.program.file(f"PS_BIN/MapTable/MapTable_{number:04d}.dat"))
        new.rows = [(*r[:18], *mixed(*r[18:])) for r in new.rows]
        tiles, ground = len(game.data("layout_tiles", 0)) // 2, len(game.data("layout_ground", 0)) // 2
        self.extend("place_layouts", b"".join(struct.pack("<4I10B4b3B3x", *(x + tiles for x in r[:3]), r[3] + ground, *r[4:]) for r in new.rows))
        self.extend("layout_tiles", struct.pack(f"<{len(new.tiles)}H", *new.tiles))
        self.extend("layout_ground", struct.pack(f"<{len(new.ground)}H", *new.ground))
        game.change("ground_kinds", b"".join(new.kinds), 0)

    def tile_set(self, number, moved, drawn):
        """The DS version counts the tiles from the first sheet on, the port as the SNES did, and says of each whether it lies in front."""
        name, out = f"PS_BIN/ChipTable/ChipTable_{number:04d}.dat", bytearray()
        if not self.program.has(name): return bytes(512 * 4 * 6)        # two places that nothing leads to
        b = self.program.file(name)
        for at in range(0, len(b), 3):
            word = b[at] | b[at + 1] << 8
            if at // 3 in drawn: word = word & 0xC00 | drawn[at // 3]
            row = moved.get(word >> 12, word >> 12 & 7)
            tile = (word & 0x3FF) + 0x100
            if tile >= WINDOW_TILES: tile += MORE_TILES - WINDOW_TILES
            out += struct.pack("<H4B", tile, row, b[at + 2] & 1, word >> 10 & 1, word >> 11 & 1)
        return bytes(out)

    def add_tiles(self):
        game = self.game
        self.extend_blocks("place_tile_sets", [self.tile_set(n, dict(moved), dict(drawn)) for n, moved, drawn in self.chips])
        # A sheet that is not quite the SNES game's gets a number of its own.
        sheets = game.blocks("ground_sheets", 0); numbers, rows = {}, []
        empty = [n for n, sheet in enumerate(sheets) if not sheet]
        def added(art): number = empty.pop(0); sheets[number] = art; return number
        for number in range(OLD_SETS, SETS): rows.append(self.field[SHEET_SETS + 8 * number:SHEET_SETS + 8 * number + 8])
        used = {r[1] for r in self.records[OLD:]}
        def shows_last(chip):
            name = f"PS_BIN/ChipTable/ChipTable_{chip:04d}.dat"
            b = self.program.file(name) if self.program.has(name) else b""
            return any((b[at] | b[at + 1] << 8) & 0x3FF >= 6 * SHEET_TILES for at in range(0, len(b), 3))
        last = {r[1] for r in self.records[OLD:] if shows_last(r[2])}
        def number_of(sheet):
            if sheet == NOTHING: return NOTHING
            if sheet not in numbers:
                art = (picture(self.program, sheet) or b"")[:SHEET_TILES * TILE]
                there = sheets[sheet] if sheet < 224 else b""
                if there[:len(art)] == art and there: numbers[sheet] = sheet
                else: numbers[sheet] = added(art)
            return numbers[sheet]
        # The seventh of a set is no ground: the pictures of moving tiles, which the port has elsewhere. After the sixth comes the eighth.
        rows = [bytes([*map(number_of, r[:6]), NOTHING, number_of(r[7]) if OLD_SETS + n in last else NOTHING]) if OLD_SETS + n in used else bytes([NOTHING]) * 8 for n, r in enumerate(rows)]
        self.own_sheets = {}                    # of the old sets, those whose sheets the DS version has changed
        for number in sorted(used):
            if number >= OLD_SETS: continue
            there = game.data("ground_sheet_sets", 0)[8 * number:8 * number + 8]
            here = self.field[SHEET_SETS + 8 * number:SHEET_SETS + 8 * number + 8]
            here = bytes([*map(number_of, here[:6]), there[6], number_of(here[7]) if number in last else there[7]])
            if here != there: self.own_sheets[number] = OLD_SETS + len(rows); rows.append(here)
        records = bytearray(game.data("place_records", 0))
        for n in range(OLD, PLACES): records[18 * n + 1] = self.own_sheets.get(records[18 * n + 1], records[18 * n + 1])
        same = {}
        for n, drawn in self.redrawn.items():   # a sheet with the tiles that are drawn anew
            key = records[18 * n + 1], str(drawn)
            if key in same: records[18 * n + 1] = same[key]; continue
            own = bytearray(rows[records[18 * n + 1] - OLD_SETS])
            which = next(iter(drawn.values()))[0] // SHEET_TILES
            sheet = bytearray(sheets[own[which]].ljust(SHEET_TILES * TILE, b"\0"))
            for tile, _, art in drawn.values(): sheet[TILE * (tile % SHEET_TILES):TILE * (tile % SHEET_TILES + 1)] = art
            own[which] = added(bytes(sheet))
            records[18 * n + 1] = same[key] = OLD_SETS + len(rows); rows.append(bytes(own))
        assert len(sheets) <= NOTHING
        game.change("place_records", records, 0)
        self.extend("ground_sheet_sets", b"".join(rows))
        game.change_blocks("ground_sheets", sheets, 0)
        print(f"  sheets of tiles: {sum(map(bool, sheets))}, sets of them: {OLD_SETS + len(rows)}")

    def add_colours(self):
        out = b""
        assert max(r[4] for r in self.records[OLD:]) == LAST_COLOURS
        for number, rows in [(n, range(1, 8)) for n in range(OLD_COLOURS, LAST_COLOURS + 1)] + [
                (n, [{low: row for row, low in moved}.get(row, row) for row in range(1, 8)]) for n, _, moved in self.rows]:
            name = f"Map/Bg/BgPlt_{number:04d}_ncl.bin"
            data = self.program.unpacked(name)[HEAD:] if self.program.has(name) else bytes(512)
            # Of an old palette the SNES game's own rows, which its other places show; the DS version has them in other shades.
            of_snes = self.game.data("place_colours", 0)[210 * number:210 * number + 210] if number < OLD_COLOURS else b""
            out += b"".join(of_snes[30 * row - 30:30 * row] if of_snes and row < 8 else data[32 * row + 2:32 * row + 32] for row in rows)
        self.extend("place_colours", out)
        # What moves of them: only number 90 is new, and has nothing but turns, two bytes less than what takes pictures.
        rows = [(0,) * 7] * 6
        at = COLOUR_MOVES + struct.unpack_from("<H", self.field, COLOUR_MOVE_OF + 2 * 90)[0]
        for _ in range(6):
            kind, first, count, frames = self.program.arm9[at:at + 4]
            if kind < 0x10: at += 1; rows.append((0,) * 7); continue
            assert kind >> 4 in (2, 3)
            at += 4; rows.append((kind >> 4, (kind & 15) + 1, first, count, frames, 0, 0))
        self.extend("place_moving_colours", b"".join(struct.pack("<5Bx2H", *r) for r in rows))
        # Those with rows that are not their own: nothing moves in these.
        moving, element = self.game.data("place_moving_colours", 0), 60
        while len(moving) < element * (LAST_COLOURS + 1): moving += bytes(element)
        for _, moves, moved in self.rows:
            own = bytearray(moving[element * moves:element * (moves + 1)])
            for at in range(0, element, 10):
                if own[at + 2] // 16 in dict(moved).values(): own[at:at + 10] = bytes(10)
            moving += own
        self.game.change("place_moving_colours", moving, 0)

    def add_exits(self):
        starts, blocks = struct.unpack_from(f"<{PLACES + 1}H", self.field, EXIT_OF), []
        for a, b in zip(starts[OLD:], starts[OLD + 1:]):
            rows = [struct.unpack_from("<4BH2B", self.field, EXITS + 8 * n) for n in range(a, b)]
            blocks.append(b"".join(struct.pack("<4BH4B", x, y, (size & 0x7F) + 1, size >> 7, place, to_x, to_y, facing, 0)
                                   for x, y, size, facing, place, to_x, to_y in rows))
        self.extend_blocks("place_exits", blocks)

    def add_chests(self):
        starts, blocks = list(struct.unpack_from(f"<{PLACES}H", self.field, CHEST_OF)), []
        starts.append((EXITS - CHESTS) // 4)
        for a, b in zip(starts[OLD:], starts[OLD + 1:]):
            rows = [(n, *struct.unpack_from("<BBH", self.field, CHESTS + 4 * n)) for n in range(a, b)]
            blocks.append(b"".join(struct.pack("<4B2H", x, y, what >> 15, 0, (what & 0x7FFF) * 2 if what >> 15 else self.items.number(what), n)
                                   for n, x, y, what in rows))
        self.extend_blocks("place_chests", blocks)

    def add_scripts(self, list_of):
        """The scripts, and all the questions they ask."""
        self.scripts, self.unmoved, asked = [], {}, {}
        first = struct.unpack_from("<4B2H", self.game.data("place_records", 0), 18 * OLD)
        for number in range(NO_SCRIPT + 1, PLACES):
            name = f"PS_BIN/Atel/Atel_{number:04d}.dat"
            if not self.program.has(name): self.scripts.append(b""); continue
            script, questions = converted(self.program.file(name), list_of, self.items.number)
            self.scripts.append(script); asked.update(questions)
        records = bytearray(self.game.data("place_records", 0))
        for place, number in CHANGED.items():
            if struct.unpack_from("<H", records, 18 * place + 6)[0] != number: raise SystemExit("an old place has not the script expected")
            script, questions = converted(self.program.file(f"PS_BIN/Atel/Atel_{number:04d}.dat"), list_of, self.items.number)
            struct.pack_into("<H", records, 18 * place + 6, PLACES + len(self.scripts) - (PLACES - NO_SCRIPT - 1))
            # what it asked before stands where the game's own script says
            before = choices(self.game.blocks("place_scripts")[number]); self.unmoved[len(self.scripts)] = script
            self.scripts.append(answers_moved(script, before)); asked.update({k: v for k, v in questions.items() if k not in before})
        self.game.change("place_records", records, 0)
        return asked

    def finish_scripts(self, moved):
        new = [answers_moved(s, moved) if s else s for s in self.scripts]
        print("  %d tests of answers: all as in the DS version" % sum(check_answers(self.unmoved.get(n, old), s) for n, (old, s) in enumerate(zip(self.scripts, new)) if s))
        for language in self.game.languages(): self.game.change_blocks("place_scripts", self.game.blocks("place_scripts", language) + new, language)
        rows = b""
        data = self.program.file("PS_BIN/AtelObjPalette.bin")
        for row in range(12):                   # colours that scripts put on an object, by their number
            colours = struct.unpack_from("<16H", data, 32 * row)
            rows += struct.pack("<17H", {10: 3, 11: 13}.get(row, 16), *colours)
        self.game.sections.append([0, "event_colours", 34, 12, rows])
