"""The scenery beside those of the DS version's places that go on out of doors, laid tile by tile out of its own maps. Each place has a function that
says for a layer (0 or 1) and a tile beside it which tile of which map stands there: (place, column, row), and True behind it if it is turned left to
right. Columns and rows count from the first that the place shows. Other places are laid of larger pieces (side_pieces.py), some with a view behind them
that goes on for itself."""

from collections import Counter
from convert import field_sides
from extra.side_pieces import PIECES

NOTHING, WOOD = (535, 0, 0), 532                # 532 has a wood of eight columns and nine rows in its upper left


def wood(x, y):
    return WOOD, x % 7, 6 + y % 6


def is_plain(number): return number >= 256       # in layer 2 of 534 and 535: what is no tile of the things before the plain


def panorama(maps, k, y):
    """The plain below the Lost Sanctum: 32 columns, the second half of them the first one turned. 534 shows all, 535 its columns 0 to 7 and 22 to 28,
    two rows lower. Things that stand before it are in the same layer, so the first of these is taken that has none at that tile."""
    for column, turned in ((k, False), (31 - k, True)):
        for place, own, row in ((535, column if column < 8 else column - 13 if 21 < column < 29 or column == 21 and y > 12 else None, y), (534, column, y - 2)):
            if own is not None and row >= 0 and is_plain(maps.tile(maps.layout(place), 1, own, row)): return place, own, row, turned
    return None


def plain(maps, x, y):
    """What follows on 535's last column, and what comes before its first."""
    k = x + 13 if x > 0 else x
    for row in range(y, 1, -1):                 # where a thing hides both halves the tile above goes on
        if there := panorama(maps, k % 32, row): return there
    return NOTHING                              # the sky


def trees(x, top, y, first, last):
    """The upper edge of a wood, from one column to another: three rows in layer 1 with the plain behind them."""
    if y == top: return 535, 4 + x % 4, 15
    if x == first: return 535, 4, 15 + y - top
    if x == last: return 535, 7, 15 + y - top
    return 535, 5 + x % 2, 15 + y - top


def look_out(maps, layer, x, y):
    """535: on the left the path goes on along the wood, on the right there is the wood alone."""
    first, last, top = (-20, -13, 13) if x < -12 else (-8, -5, 15) if -8 <= x <= -5 else (20, 40, 13) if x >= 20 else (None, None, 16)
    if x < 0 and y >= 18:
        if y == 18: return 534, 29 + x % 2 * 2, 10
        if y < 22: return 535, x % 2, y
        low = x < -7
        if layer == 1: return 535, x % 2 if y == 22 else 3, y
        if y == 22: return NOTHING if low else (535, 2 + (x + 2) % 4, 23) if (x + 2) % 4 < 2 else (535, (x + 2) % 4 - 2, 22)
        return (535, 1 + x % 4, 23) if low else (532, x % 7, 6)
    if y < top: return NOTHING if layer == 0 else plain(maps, x, y)
    if first is None:
        if layer == 0: return (535, x % 4, y) if y < 18 else wood(x, y)
        return plain(maps, x, y) if y == 16 else (535, x % 4, 17) if y == 17 else wood(x, y)
    if layer == 0: return trees(x, top, y, first, last) if y < top + 3 else wood(x, y) if y >= 18 else (535, x % 4, 17)
    return plain(maps, x, y) if y == top or x in (first, last) and y < 17 else wood(x, y)


# By place: its function, and by how much the numbers of the maps are higher: in the middle ages the same ones have four others, with art of their own.
LAID = {535: (look_out, 0), 649: (look_out, 0), 539: (look_out, 4)}


def lay(maps, place, side, turned_left_to_right):
    """Puts the scenery into the side of a place's first two layers."""
    laid, later = LAID[place]
    for column in side.beside():
        for row in range(side.top, side.top + side.rows):
            for layer in side.ground_layers():
                of, x, y, *turned = laid(maps, layer, column - side.first, row - side.top)
                look = side.look_of(layer, (maps.layout(of + later), x, y))
                side.mended[layer, column, row] = turned_left_to_right(look) if turned and turned[0] else look
    return side


# ---- places laid of pieces ----

# Places whose map is one of the others in the colours of another time: that place, and by how much the numbers of all the maps are higher.
AS_PIECES = {536: (532, 4), 537: (533, 4), 665: (624, None), 666: (624, None)}


def numbers(maps, place, *boxes):
    """The map tiles in the second layer of a place, by first and last column and row."""
    return {maps.tile(maps.layout(place), 1, x, y) for x0, x1, y0, y1 in boxes for x in range(x0, x1 + 1) for y in range(y0, y1 + 1)}


def hills(maps, place):
    """The second layer behind the pieces beside 534 and 538: the map tiles that are the view, and which one stands at a column and row of it."""
    also, top = place + 1, 18 if place == 538 else 0
    view = {n for n in numbers(maps, 534, (0, 31, 0, 15)) | numbers(maps, 535, (0, 15, 0, 23)) if n >= 256}
    there = {}
    for y in range(24):
        for x in range(16): there.setdefault(maps.tile(maps.layout(also), 1, x, y), (also, x, y))

    def at(column, row, right):
        k = column % 32
        if row < 5: return place, 12, top + 2, False                        # the sky
        half = min(k, 31 - k)
        for number in (256 + 16 * (row - 5) + half if row < 12 else 352,):
            for c, turned in ((k, False), (31 - k, True)):
                if row < 12 and maps.tile(maps.layout(place), 1, c, top + row) in view: return place, c, top + row, turned
            if number in there: return (*there[number], k > 15)
        return at(column, row - 1, right)
    return view, at


def snowy_hills(maps, place):
    """The same behind those beside 603 and 607. 607 has the view's first 16 columns, 603 the same nine rows higher. At 607's right end stand its
    first seven columns once more, so it is turned back there."""
    down = 9 if place == 603 else 0
    view = (numbers(maps, 607, (0, 9, 0, 18), (28, 31, 0, 33)) | numbers(maps, 603, (0, 11, 0, 7), (0, 2, 8, 12)) | numbers(maps, 605, (24, 31, 0, 13))
            | {267}) - {0} - {maps.tile(maps.layout(q), 1, x, y) for q, x, y in ((605, 25, 11), (605, 26, 13), (607, 2, 21))}
    if place == 603: view |= numbers(maps, 603, (12, 26, 2, 5))
    known = (view | numbers(maps, 607, (0, 16, 10, 21))) - {0, 368, maps.tile(maps.layout(607), 1, 2, 21)}

    def at(column, row, right):
        if right and place == 607:                                      # turned back at the edge, where the view's column 6 stands
            own = maps.tile(maps.layout(607), 1, 63 - column, row)
            if row < 19 and own in view and column == 32: return 607, 31, row, True
            column = 31 - (38 - column) if column < 39 else column - 39
        k, row = column % 32, row + down
        k, turned = (k, False) if k < 16 else (31 - k, True)
        number = maps.tile(maps.layout(607), 1, k, min(row, 33))
        if row <= 10: return 607, 12, 0, False                          # the sky
        if row > 19 or row == 19 and k > 12 or number not in known: return 607, 31, 33, False      # the dark foot of the hills
        return 607, k, row, turned
    return view, at


GLOWING = 615
VIEWS = {534: hills, 538: hills, 603: snowy_hills, 607: snowy_hills}


def glow(maps, side):
    """The glow of the lava, in the third layer: each piece has what its two map tiles have most often in the place itself. The lava on the right goes on
    in the glow of the last columns."""
    pair = lambda layout, x, y: (maps.tile(layout, 0, x, y), maps.tile(layout, 1, x, y))
    seen, lava = {}, pair(side.layout, 31, 0)
    for y in range(side.top, side.top + side.rows):
        for x in range(side.first, side.last + 1):
            seen.setdefault(pair(side.layout, x, y), Counter())[maps.tile(side.layout, 2, x, y)] += 1
    where = {maps.tile(side.layout, 2, x, y): (x, y) for y in range(side.top, side.top + side.rows) for x in range(side.first, side.last + 1)}
    for (column, row), source in side.cells.items():
        beside = 28 + (column - 32) % 4, row
        if column > side.last and pair(*source) == lava == pair(side.layout, *beside): at = beside
        else: at = where[seen[pair(*source)].most_common(1)[0][0] if pair(*source) in seen else 0]
        side.mended[2, column, row] = side.look_of(2, (side.layout, *at))


def lay_pieces(maps, place, side, turned):
    of, later = AS_PIECES.get(place, (place, 0))
    side.lay(None, [(maps.layout(place if later is None else source + later), *rest) for source, *rest in PIECES[of]])
    side.mend()
    if place == GLOWING: glow(maps, side)
    if place in VIEWS:
        view, at = VIEWS[place](maps, place)
        for (column, row), source in side.cells.items():
            across, down = column - side.first, row - (18 if place == 538 else side.top)       # 538 does not show its first row
            if place == 607 and column > side.last: side.mended[0, column, row] = side.look_of(0, (side.layout, 31, 0))      # nothing but the view
            if side.number(1, source) in view or place == 607 and column > side.last or place in (534, 538) and down == 15 and across < 0:
                q, x, y, over = at(across, down, column > side.last)
                look = side.look_of(1, (maps.layout(q), x, y))
                side.mended[1, column, row] = turned(look) if over else look
    return side


# ---- a bridge at night in three parts, as in 01C: its right end, its middle, its left end ----

BRIDGE = {556: (((557, 38, 16, -10, 0, 10, 15), (557, 38, 15, -10, 15, 10, 1)), None), 557: (((557, 38, 16, -10, 16, 10, 15), (557, 0, 16, 48, 16, 10, 15)), None),
          558: (((557, 0, 16, 32, 32, 10, 15), (557, 0, 15, 32, 47, 10, 1)), None)}


def bridge(maps, place):
    """The bridge itself, with the dark of its first or last column where it ends, and its sky, painted as the port does it for the old one."""
    left, right, top, foot = maps.limits(place)
    side = field_sides.Side(maps, place, [0], left, right, top, foot - top + 1, (field_sides.COLUMNS - (right - left + 1) + 1) // 2)
    side.lay((side.layout, 0 if place == 558 else right, 33 if place == 558 else foot), [])
    side.lay(None, [(maps.layout(q), *rest) for q, *rest in BRIDGE[place][0]])
    side.cells = {at: source for at, source in side.cells.items() if at in set((c, r) for c in side.beside() for r in range(top, foot + 1))}
    return [side, field_sides.painted(maps, (place,), 1, 0, 15, 16, field_sides.night_sky)]


def last_battle(side, picture):
    """The original's own rays with palettes 3, 5 and 6 where it has 5, 6 and 7."""
    there, back = {3: 5, 5: 6, 6: 7}, {5: 3, 6: 5, 7: 6}
    painted = field_sides.last_battle(side, [[there[dot // 16] * 16 + dot % 16 for dot in row] for row in picture])
    return [[[back[dot // 16] * 16 + dot % 16 for dot in row] for row in rows] for rows in painted]


def burst(maps, place):
    """The rays behind an enemy as large as the screen are those of the original's last battle in other colours, so its painter does for them. The enemy
    itself ends with the picture."""
    left, right, top, foot = maps.limits(place)
    enemy = field_sides.Side(maps, place, [0], left, right, top, foot - top + 1, (field_sides.COLUMNS - (right - left + 1) + 1) // 2)
    enemy.lay((enemy.layout, 0, 0), [])
    return [enemy, field_sides.painted(maps, (place,), 1, 0, 15, (1, 14), last_battle)]


PAINTED = {556: bridge, 557: bridge, 558: bridge, 592: burst}
