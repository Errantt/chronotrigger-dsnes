"""The scenery beside those of the DS version's places that go on out of doors, laid tile by tile out of its own maps. Each place has a function that
says for a layer (0 or 1) and a tile beside it which tile of which map stands there: (place, column, row), and True behind it if it is turned left to
right. Columns and rows count from the first that the place shows."""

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
