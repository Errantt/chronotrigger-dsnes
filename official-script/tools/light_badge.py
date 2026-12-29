"""Crono's kind of magic on the equipment screen: "Light", as the official text calls it, for the SNES game's "Lightning".

No release has this badge. It is drawn anew in the SNES badge's place, size and colours: the background is the player's own, with what the old
letters covered filled in and its dark streak moved along behind the h and the t; the letters are by hand, shaded as the SNES ones are where
they lie on the gold and on the streak.
"""
import zlib

FIRST, ACROSS, WIDE, HIGH = 256, 6, 48, 16             # the badge's first tile among the menus', tiles in a row, its dots
TILE = 64
CRC = 0xA4508844

# Row -> marks, from column 2 on: where the letters L, i, g, h and t cover the background.
OLD_LETTERS = {2: "xxx.x.xxx......xx....xx..", 3: "xxxxxxxxx......xx....xx..", 4: "xxx.xxxx..xxx.xxx..xxxxxx",
               5: "xxx...xx.xxxxxxxxxxxxxxx.", 6: "xxx...xx.xx.xxxxxxxx.xx..", 7: "xxx...xxxx..xxxxxxxx.xx..",
               8: "xxx...xx.xx.xxxxxxxx.xx..", 9: "xxxxxxxx.xxxxxxxxxxx.xxxx", 10: "xxxxxxxx.xxxxxxxxxxx..xxx",
               11: "xxxxxx...xxxxxxxxxx......", 12: ".........xxxxx..........."}
# Row -> what lies under the old letters.
UNDER = {2: "..bcc.c.ccc......66....55.......cd..............", 3: "..bcccccccc......86....55.......cc..............",
         4: "..bbb.bbbc..bbc.865..55555555568.........8888...", 5: "..ccc...bb.bba88655555555555555688.bbbb..b8888..",
         6: "..ccc...b8.ab.a8655556.65.55555568.abbb8.bb.ba..", 7: "..ccd...cb86..86555556.65.55555556.68.bb.8..8a..",
         8: "..bcd...c8.56.65555556.55.55555555.68.bb.b8.8a..", 9: "..bccccba8.55555555556.55555555555.68.bb.bb88a..",
         10: "..ccbba886.55555555556..5555555556.88.bb.bb.88..", 11: "..bbb886...5555555555....................bb888..",
         12: "...........55555.........................8665..."}
# Row -> how far the streak moves to the right.
MOVES = {2: 2, 3: 4, 4: 5, 5: 6, 6: 6, 7: 6, 8: 6, 9: 6, 10: 6, 11: 5, 12: 3}
STREAK = 16, 35                                        # its first column and its last
# Column, then row -> dots.
LETTERS = [
    (6, {2: "2fff", 3: "2fff", 4: "2fff", 5: "2fff", 6: "2fff", 7: "2fff", 8: "2fff", 9: "2fff", 10: "2fff", 11: "2fff222",
         12: "2ffffff", 13: "9999999"}),
    (14, {2: "111", 3: "111", 4: "999", 5: "2ff", 6: "2ff", 7: "2ff", 8: "2ff", 9: "2ff", 10: "2ff", 11: "2ff", 12: "2ff", 13: "999"}),
    (18, {5: ".211112", 6: "2111111", 7: "f11..11", 8: "f11..11", 9: "f11..11", 10: "211.11f", 11: ".21111f", 12: "449.92f",
         13: "fff2fff", 14: ".2fff2."}),
    (26, {2: "911d", 3: "911d", 4: "9117.11..", 5: "91177dd2.", 6: "91141114d", 7: "9114.911d", 8: "9114.9117", 9: "9113.9117",
         10: "9113.9114", 11: "9112.9113", 12: "9ff1.9112", 13: "9999.9998"}),
    (35, {2: "..11d..", 3: "..11d..", 4: "..11d..", 5: "1774d77", 6: "2112d11", 7: "..11d1.", 8: "..11d1.", 9: "..1171.",
         10: "..1171.", 11: "..11477", 12: "...1112"}),
]


def covered(old, y, x):
    if y not in OLD_LETTERS: return False
    if 2 <= x <= 26 and OLD_LETTERS[y][x-2] != "." or 26 <= x <= 31 and 4 <= y <= 10: return True
    return old[y][x] in (1, 2, 3, 4, 7, 9, 15) or 2 <= y <= 10 and old[y][x] == 13 and 17 <= x <= 31


def moved(y, row):
    by = MOVES.get(y, 0)
    if not by: return row
    first, last = STREAK
    left = first + by + (2 if y < 11 else 0)
    return [row[min(first, round(x * first / left))] if x <= left else row[max(first + 1, x - by)] if x <= last + by
            else row[last + 1 + round((x - last - 1 - by) * 11 / (11 - by))] for x in range(WIDE)]


def light(old):
    """The new badge's rows from the old one's."""
    rows = [moved(y, [int(UNDER[y][x], 16) if covered(old, y, x) else old[y][x] for x in range(WIDE)]) for y in range(HIGH)]
    for column, letter in LETTERS:
        for y, dots in letter.items():
            for x, dot in enumerate(dots, column):
                if dot != ".": rows[y][x] = int(dot, 16)
    return rows


def add_light_badge(game):
    tiles = bytearray(game.data("menu_loaded_tiles"))
    at = lambda y, x: (FIRST + y // 8 * ACROSS + x // 8) * TILE + y % 8 * 8 + x % 8
    old = [[tiles[at(y, x)] for x in range(WIDE)] for y in range(HIGH)]
    if zlib.crc32(bytes(sum(old, []))) != CRC: raise SystemExit("the Lightning badge is not the one this tool knows")
    for y, row in enumerate(light(old)):
        for x, dot in enumerate(row): tiles[at(y, x)] = dot
    game.change("menu_loaded_tiles", tiles)
