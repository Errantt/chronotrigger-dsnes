"""The menu font of our own: the SNES menu letters, cut narrower so that the official names fit. Letters in EXACT are the SNES's own, dot
for dot, and are read from the player's game.dat; only their blank columns go. The others are drawn here, each after the SNES letter:
c the letter, a its dark shadow, b the grey one. A letter is as wide as its last c, and a dot more to the next; all digits have 7 dots with
that, and a blank 4.

The game draws names and the menus' words with it where game.dat has the sections (world/names.c, menu/narrow_text.c).
"""
EXACT = "ABDEFGHIJKMNOPQRTUVWXYZfklmwx:.,'-!"
OWN = {
    'C': ".cccca. ccaaaca cca..ab cca.... cca.... cca..ca accccab .aaaab.".split(),
    'L': "cca.... cca.... cca.... cca.... cca.... cca.... cccccca aaaaaaa".split(),
    'S': ".cccca. ccaaaca ccab.aa .ccccab .aaaaca cc...ca accccab .aaaab.".split(),
    'a': "....... ....... .ccca.. ccacca. ccacca. ccbcca. .ccacca .aaaaaa".split(),
    'b': "cca... cca... cccca. ccacca ccacca ccbcca cccca. aaaa..".split(),
    'c': "...... ...... .cccca ccaaaa cca... cca... .cccca .aaaaa".split(),
    'd': "...cca ...cca .cccca ccacca ccacca ccbcca .cccca .aaaaa".split(),
    'e': "...... ...... .ccca. ccacca ccccca ccaaa. .cccca .aaaaa".split(),
    'g': "...... ...... .cccca ccacca ccacca .cccca .aacca ccccab".split(),
    'h': "cca... cca... cca... cccca. ccacca ccacca ccacca ......".split(),
    'i': "... cca ..b cca cca cca cca ...".split(),
    'j': "..... ..cca ....b ..cca ..cca ..cca cacca .ccab".split(),
    'n': "...... ...... cccca. ccacca ccacca ccacca ccacca aaaaab".split(),
    'o': "...... ...... .ccca. ccacca ccacca ccbcca .ccca. .aaa..".split(),
    'p': "...... ...... cccca. ccacca ccbcca cccca. ccaa.. cca...".split(),
    'q': "...... ...... .cccca ccacca ccbcca .cccca .aacca ...cca".split(),
    'r': "..... ..... ccacc cccaa cca.. cca.. cca.. aaa..".split(),
    's': "...... ...... .cccca ccaaaa accca. .aacca cccca. aaaa..".split(),
    't': ".cca. .cca. cccc. acca. .cca. .cca. .acca ..aaa".split(),
    'u': "...... ...... ccacca ccacca ccacca ccbcca .ccca. .aaa..".split(),
    'v': "...... ...... ccacca ccacca ccbcca .ccca. ..ca.. ..aa..".split(),
    'y': "...... ...... cc.cca cc.cca .cccab ..cab. .ccab. ccab..".split(),
    'z': "...... ...... ccccca aaccab .ccab. ccab.. ccccca aaaaaa".split(),
    '0': ".cccca. ccaacca cca.cca cca.cca cca.cca cca.cca accccab .aaaab.".split(),
    '1': "..cca. .ccca. .acca. ..cca. ..cca. ..cca. .cccca .aaaab".split(),
    '2': ".cccca. ccaacca aaa.cca ..cccab .ccaab. ccab... cccccca aaaaaaa".split(),
    '3': ".cccca. ccaacca aab.cca ..cccab ..aacca cc..cca accccab .aaaab.".split(),
    '4': "...ccca ..cccca .ccacca cca.cca cccccca aaaacca ....cca ....aa.".split(),
    '5': "cccccca ccaaaa. ccccca. ccaacca aa..cca cca.cca .cccca. .aaaa..".split(),
    '6': ".cccca. ccaacca cca.... ccccca. ccaacca cca.cca .cccca. .aaaa..".split(),
    '7': "cccccca ccaacca aaa.cca ...cca. ...cca. ..cca.. ..cca.. ..aaa..".split(),
    '8': ".cccca. ccaacca cca.cca .cccca. ccaacca cca.cca acccca. .aaaa..".split(),
    '9': ".cccca. ccaacca cca.cca .ccccca .aaacca cc..cca acccca. .aaaa..".split(),
    '/': ".....ca ....ca. ....ca. ...ca.. ..ca... .ca.... ca..... a......".split(),
}
SPACE, SPACE_DOTS, DIGIT_DOTS, COLON = 0xEF, 4, 7, 0x2D      # the menus' colon has a place of its own
SECTION, WIDTHS = "narrow_letters", "narrow_letter_widths"


def trimmed(tile):
    """The SNES letter as rows of dots, from its first column with a letter's dot on."""
    first = min(i % 8 for i, v in enumerate(tile) if v & 3 == 3)
    return [[tile[y * 8 + x] & 3 if x < 8 else 0 for x in range(first, first + 8)] for y in range(8)]


def add_narrow_letters(game, codes):
    tiles, dots, widths = game.data("menu_loaded_tiles"), bytearray(256 * 64), bytearray(256)
    places = {codes[c]: c for c in codes if codes[c] != codes["—"]} | {COLON: ":"}
    for code, letter in places.items():
        if letter in OWN: rows = [["_ab".find(p) if p in "ab" else 3 if p == "c" else 0 for p in r.ljust(8, ".")] for r in OWN[letter]]
        else:
            tile = tiles[(COLON if letter == ":" else code) * 64:][:64]
            if not any(v & 3 == 3 for v in tile): continue
            rows = trimmed(tile)
        dots[code * 64:code * 64 + 64] = bytes(v for r in rows for v in r)
        widths[code] = DIGIT_DOTS if letter.isdigit() else 2 + max(x for r in rows for x in range(8) if r[x] == 3)
    widths[SPACE] = SPACE_DOTS
    for name, size, data in ((SECTION, 64, dots), (WIDTHS, 1, widths)):
        game.sections = [s for s in game.sections if s[1] != name] + [[1, name, size, 256, bytes(data)]]
