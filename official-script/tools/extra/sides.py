"""What stands beside the DS version's own places in a wide window, laid by the port's own rules (native/ct/tools/convert/field_sides.py) and in its
form (src/data/field_sides_tables.h)."""
import struct
from collections import Counter
from convert import field_sides
from convert.field_sides import COLUMNS, DOTS, NOTHING, SCREEN, Look, Side, Written
from extra import side_scenery

SHEET, TILES, MORE_TILES, FIRST_MORE = 128, 1024, 132, 1024 + 8192     # the port's numbers of tiles: field/field_video.h
ENOUGH = .97                                    # so much of the edge is dark: the rest is a tile of another dark at the foot
RECORD, LAYOUT = "<4B2H6BHBx", "<4I10B4b3B3x"


class Maps(field_sides.Maps):
    """All places, out of the finished tables. A new place names its sheets, its map tiles and its moving tiles apart; here the three have one
    number together, where an old one has the number of its set."""

    def __init__(self, game):
        data, blocks = lambda name: game.data(name, 0), lambda name: game.blocks(name, 0)
        self.records, self.kinds, numbers = [], [], {}
        for song, sheets, over, colours, layout, script, left, right, top, foot, whole, _, tiles, moving in struct.iter_unpack(RECORD, data("place_records")):
            kind = NOTHING if sheets == NOTHING else numbers.setdefault((sheets, tiles, moving), 256 + len(numbers))
            self.records.append((song, kind, over, colours, layout, script, left, right, top, foot, whole))
        self.parts = {number: kind for kind, number in numbers.items()}
        self.layouts = list(struct.iter_unpack(LAYOUT, data("place_layouts")))
        words = data("layout_tiles")
        self.tiles = list(struct.unpack("<%dH" % (len(words) // 2), words))
        tile_sets = blocks("place_tile_sets")
        self.sets = {number: tile_sets[tiles] for number, (_, tiles, _) in self.parts.items()}, blocks("place_over_sets")
        self.sheet_sets, self.sheets = data("ground_sheet_sets"), (blocks("ground_sheets"), blocks("over_sheets"))
        self.colours_of = data("place_colours")
        self.moving, self.moving_sheets = data("place_moving_tiles"), blocks("moving_tile_sheets")
        self.ground_sets, self.sets_of, self.seen_parts = {}, {}, {}
        for place, record in enumerate(self.records):
            if record[1] != NOTHING:
                self.sets_of.setdefault(record[4], []).append(record[1])
                self.seen_parts.setdefault(record[4], set()).add(self.limits(place))

    def ground(self, number):
        if number not in self.ground_sets:
            sheets, _, moving = self.parts[number]
            art, moves, row = bytearray((FIRST_MORE + MORE_TILES) * 64), set(), self.sheet_sets[sheets * 8:sheets * 8 + 8]

            def put(first, dots):
                """Tiles by the port's numbers: those of the original up to the window's, the others behind the sides' own."""
                here = max(0, min(len(dots) // 64, 0x3FC - first)) * 64
                art[first * 64:first * 64 + here] = dots[:here]
                at = (FIRST_MORE + max(0, first - 0x3FC)) * 64
                art[at:at + len(dots) - here] = dots[here:]
            for n, sheet in enumerate((*row[:6], row[7])):
                if sheet != NOTHING: put(256 + n * SHEET, self.sheets[0][sheet][:SHEET * 64])
            for n in range(12) if moving != NOTHING else ():
                first, *others = struct.unpack_from("<17H", self.moving, moving * 12 * 34 + n * 34)
                if first != 0xFFFF:
                    put(first, self.moving_sheets[moving][others[8] * 64:others[8] * 64 + 256])
                    moves.update(range(first, first + 4))
            self.ground_sets[number] = bytes(art), moves
        return self.ground_sets[number]


# New places that show an old one's map, with its map tiles: the port has laid what stands beside that one already.
AS_OLD = {625: 0x126, 626: 0x188, 627: 0x083, 628: 0x013, 629: 0x0D4, 630: 0x0A0, 631: 0x0B0, 632: 0x131, 633: 0x199, 634: 0x070, 635: 0x048,
          636: 0x0ED, 638: 0x142, 640: 0x184, 641: 0x03C, 642: 0x030, 643: 0x0D9, 644: 0x08E, 645: 0x017, 646: 0x051, 659: 0x07E, 660: 0x0FA}

# Maps with several rooms, as ROOMS and BESIDE in field_side_rooms.py: a tile of the dark, and the rooms, each of parts: the first and last column,
# the first row and how many rows. Loose pieces that a script copies from are rooms of their own.
ROOMS = {
    543: ((0, 0), (((46, 60, 0, 26),),)),        # a column narrower than the original's screen
    647: ((0, 0), (((16, 31, 2, 14),),)),       # a scene looks past its edge
    546: ((24, 0), (((0, 24, 0, 39),), ((25, 35, 0, 12),), ((37, 45, 0, 12),), ((25, 45, 12, 27),))),
    598: ((24, 60), (((0, 39, 0, 64), (40, 45, 0, 25), (40, 45, 48, 16), (46, 63, 0, 16), (46, 59, 16, 6), (46, 63, 22, 42)),
                     ((40, 45, 25, 12),), ((40, 45, 37, 11),), ((60, 63, 16, 6),))),
    614: ((0, 63), (((0, 22, 0, 64), (24, 63, 0, 64), (23, 23, 0, 35), (23, 23, 41, 23)), ((23, 23, 35, 6),))),
    621: ((0, 0), (((3, 6, 11, 21), (7, 10, 22, 10)), ((7, 19, 2, 12), (11, 19, 14, 12)), ((20, 39, 0, 11),), ((44, 61, 0, 9),), ((20, 23, 11, 21),),
                   ((24, 39, 11, 8), (35, 39, 19, 4)), ((24, 34, 19, 13),), ((40, 48, 6, 17),), ((49, 59, 11, 12),), ((35, 59, 23, 9),))),
}
BESIDE = {614: ((0, 23, 23, 35, 6, 22, 35, 1, 6),)}


# What runs on past the edge of a place: place, the place whose map it is from, its column and row, columns and rows, the column and row it is laid
# at, and how often side by side. Walls that go on nowhere get the end that the same walls have in 623.
RUNS_ON = {
    619: ((623, 0, 25, 1, 3, -1, 4, 1), (623, 0, 29, 1, 3, -1, 7, 1), (623, 17, 25, 1, 3, 16, 4, 1), (623, 17, 29, 1, 3, 16, 7, 1)),
    620: ((620, 2, 17, 3, 2, -10, 17, 4), (620, 2, 22, 3, 3, -10, 22, 4), (620, 27, 17, 3, 2, 30, 17, 4), (620, 27, 22, 3, 3, 30, 22, 4),
          (620, 30, 52, 3, 8, 30, 52, 1), (620, 21, 52, 12, 8, 33, 52, 1)),
}


def dark_round(maps, place):
    """The side of a place that ends in the dark within its first and last column: there the walls' outlines stand, so the port's rule for a rim of
    one colour does not see it. Each hand has a dark of its own."""
    left, right, top, foot = maps.limits(place)
    if maps.records[place][1] == NOTHING or not SCREEN - 1 <= right - left + 1 < COLUMNS - 2: return None
    layers = [layer for layer in range(3) if maps.goes_along(place, layer)]
    side = Side(maps, place, layers, left, right, top, foot - top + 1, (COLUMNS - (right - left + 1) + 1) // 2)
    columns, rows = maps.size(side.layout, 0)
    fills = []
    for column, dot in ((left, 0), (right, DOTS - 1)):
        edge, overs = Counter(), Counter()
        for row in range(top, foot + 1):
            source = side.layout, column, row
            looks = [side.look_of(layer, source) for layer in side.ground_layers()]
            edge.update(side.seen_dot(looks, dot, line) for line in range(DOTS))
            if 2 in layers: overs[side.number(2, source)] += 1
        (colour, many), over = edge.most_common(1)[0], overs.most_common(1)[0][0] if overs else 0
        if many < sum(edge.values()) * ENOUGH and place not in RUNS_ON: return None
        fills.append(next(((side.layout, x, y) for y in range(rows) for x in range(columns) if field_sides.one_colour(side, (side.layout, x, y)) == colour
                           and (2 not in layers or side.number(2, (side.layout, x, y)) == over)), None))
    others = any(maps.seen(place, layer) and not maps.goes_along(place, layer) for layer in (1, 2))
    if None in fills or not others and all(field_sides.one_colour(side, fill) == 0 for fill in fills): return None
    for column in side.beside():
        for row in range(top, foot + 1): side.cells[column, row] = fills[column > right]
    for source, column, row, wide, high, to, to_row, times in RUNS_ON.get(place, ()):
        for x in range(wide * times):
            for y in range(high):
                if (to + x, to_row + y) in side.cells: side.cells[to + x, to_row + y] = maps.layout(source), column + x % wide, row + y
    return side


def turned(look):
    """A map tile left to right."""
    return Look([line[::-1] for line in look.dots], [(tile, palette, high, not across, down) for tile, palette, high, across, down in
                                                     (look.cells[n] for n in (1, 0, 3, 2))])


def out_of_doors(maps, place):
    left, right, top, foot = maps.limits(place)
    side = Side(maps, place, [layer for layer in ((0, 1, 2) if place == side_scenery.GLOWING else (0, 1)) if maps.goes_along(place, layer)], left, right, top, foot - top + 1,
                (COLUMNS - (right - left + 1) + 1) // 2)
    return (side_scenery.lay if place in side_scenery.LAID else side_scenery.lay_pieces)(maps, place, side, turned)


def has_scenery(place):
    return place in side_scenery.LAID or place in side_scenery.PIECES or place in side_scenery.AS_PIECES


def rooms_of(place, old):
    if place not in ROOMS: return old[AS_OLD[place]] if place in AS_OLD else b""
    dark, rooms = ROOMS[place]
    return b"".join(struct.pack("<10BH", *part, room, 0, *dark, 1, 1, 0) for room, parts in enumerate(rooms) for part in parts) + b"".join(
        struct.pack("<10BH", first, last, top, rows, room, 1, *lies, 0) for room, first, last, top, rows, *lies in BESIDE.get(place, ()))


def add(game, first, places):
    maps, written = Maps(game), Written()
    numbers = list(struct.unpack("<%dH" % first, game.data("side_set_of_place", 0)))
    sets, rooms, before = game.blocks("side_sets", 0), game.blocks("place_rooms", 0), len(game.data("side_tiles", 0)) // 2
    laid, sides = Counter(), []                   # Written knows a side by its place in memory, so all of them stay
    for place in range(first, places):
        side = None if place in ROOMS or place in AS_OLD else (
            side_scenery.PAINTED[place](maps, place) if place in side_scenery.PAINTED else out_of_doors(maps, place) if has_scenery(place) else field_sides.of_one_colour(maps, place) or dark_round(maps, place))
        sides.append(side)
        numbers.append(numbers[AS_OLD[place]] if place in AS_OLD else 0xFFFF if side is None else len(sets) + written.number_of(side if isinstance(side, list) else [side]))
        laid["as an old place" if place in AS_OLD else "rooms" if place in ROOMS else "scenery" if has_scenery(place) or place in side_scenery.PAINTED else "the dark" if side else "nothing"] += 1
    game.change("side_set_of_place", struct.pack("<%dH" % places, *numbers), 0)
    record = struct.Struct("<6BHI")
    new = [b"".join(record.pack(*r[:-1], r[-1] + before) for r in record.iter_unpack(rows)) for rows in written.sets]
    for name, more in (("side_sets", new), ("side_looks", written.looks), ("side_art", written.art), ("side_over_art", written.over_art)):
        game.change_blocks(name, game.blocks(name, 0) + more, 0)
    game.change("side_tiles", game.data("side_tiles", 0) + struct.pack("<%dH" % len(written.tiles), *written.tiles), 0)
    game.change_blocks("place_rooms", rooms + [rooms_of(place, rooms) for place in range(first, places)], 0)
    print("  beside the places:", dict(laid))
