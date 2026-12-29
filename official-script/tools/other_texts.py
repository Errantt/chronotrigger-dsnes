"""The texts that are not dialogue: places, explanations, messages, chapters. The DS version's words, each in the room the SNES game has for it.

What it has no words for, or words that need more room, stays as it is and is listed by `add_texts`.
"""
import re, struct
from snes_rows import OFFICIAL_ITEM, SNES_ITEM, middle_of, spots_of

SPACE, THIN = 0xEF, 0xF5                      # F5 has no letter in the SNES font: a gap of 2 dots, for lines a little too long
NAMES = {"NAME_CRO": 0x13, "NAME_MAR": 0x14, "NAME_LUC": 0x15, "NAME_ROB": 0x16, "NAME_FRO": 0x17, "NAME_AYL": 0x18, "NAME_MAG": 0x19}
NAME_DOTS, LINE_DOTS, MENU_DOTS, PLACE_DOTS, TITLE_DOTS = 36, 240, 211, 128, 128      # 211: the longest help of the SNES game
EMPTY = b"\0"
RACE_RECORDER = 0xDD
MODE_DOTS = 188
STORY_NAME = 24                               # letters, PAUSE_STORY_NAME
COLON = b"\x2d"                               # among the menus' own letters


class Texts:
    def __init__(self, game, ds, codes):
        self.game, self.codes, self.kept = game, codes, []
        self.widths = game.data("text_glyph_widths")
        self.read = ds.lines

    def dots(self, b): return sum(NAME_DOTS if c in NAMES.values() else self.widths[c] if c >= 0xA0 else 0 for c in b)

    def code(self, text):
        """Letters to codes. The little pictures of the elements have no letter in the SNES font and are left out."""
        out = bytearray()
        text = re.sub(r"\s*<ICON_\w+>", "", text).replace("...", "…").strip()
        quote = False
        for tag, ch in re.findall(r"<(\w+)>|(.)", text):
            if tag: out.append(NAMES[tag])
            elif ch == " ": out.append(SPACE)
            elif ch == "♥": out.append(0xF0)
            elif ch == '"': out.append(0xE2 if quote else 0xE1); quote = not quote
            else: out.append(self.codes[ch])
        return bytes(out)

    def line(self, text, room=LINE_DOTS):
        """One line, with thinner gaps if it needs them; None if it is too long even so."""
        b = self.code(text)
        if self.dots(b) > room: b = b.replace(bytes([SPACE]), bytes([THIN]))
        return b + EMPTY if self.dots(b) <= room else None

    def gap(self, dots): return bytes([SPACE]) * max(0, round(dots / self.widths[SPACE]))

    def snes_rows(self, block): return spots_of(block, self.game.blocks("text_common_words"), self.dots)[0][1]

    def put(self, section, wanted, room=LINE_DOTS, centred=False):
        """`wanted`: number -> the DS version's words. Lines that do not fit keep the SNES words and are noted. `centred`: around the SNES words' middle."""
        blocks = self.game.blocks(section)
        for n, text in wanted.items():
            b = self.line(text, room) if isinstance(text, str) else text
            if b is None: self.kept.append((section, n, text)); continue
            if centred: b = self.gap(middle_of(self.snes_rows(blocks[n])) - self.dots(b) / 2) + b
            blocks[n] = b
        self.game.change_blocks(section, blocks)


def add_texts(game, ds, codes, items_of):
    t = Texts(game, ds, codes)
    glyphs, widths = game.data("text_glyphs"), bytearray(game.data("text_glyph_widths"))
    if widths[THIN]: raise SystemExit("the place for the thin gap is taken in this game.dat")
    widths[THIN] = 2
    game.change("text_glyph_widths", widths); t.widths = widths

    places = t.read("w_map")
    t.put("world_place_names", {n: places[n] for n in range(1, 112) if places[n] and n not in (91, 92)}, PLACE_DOTS)

    # Where the DS version explains nothing (the Brave Sword and the Masamune) the SNES words stay out too.
    helps = items_of(ds, "item_mes")
    helps[RACE_RECORDER] = items_of(ds, "item_mes2")[RACE_RECORDER]      # the one key item that the SNES game explains
    # The bag's box has one line: what is too long for it has the DS version's shorter words, which it shows beside the equipment.
    short = items_of(ds, "item_sub")
    def item_help(n):
        if helps[n] == "Dummy": return ""
        if t.line(helps[n], MENU_DOTS) or not short[n]: return helps[n]
        a, b = (t.code(x) for x in short[n].split("\\"))
        return a + bytes([SPACE]) * (3 if codes["A"] <= b[0] <= codes["Z"] else 1) + b + EMPTY
    t.put("menu_item_help", {n: item_help(n) for n in range(242)}, MENU_DOTS)

    techs = t.read("tec_mes")
    # The band has a second line for what is too long (btlgfx/battle_messages.c).
    band = lambda text: t.line(text) or two_lines(t, text)
    t.put("technique_helps", {n: band(techs[n]) for n in range(1, 117)})
    # The technique screen has a second line.
    t.put("menu_technique_help", {n: techs[n] if t.dots(t.code(techs[n])) <= MENU_DOTS else two_lines(t, techs[n], MENU_DOTS) for n in range(1, 117)})
    speeches = t.read("mon_tec")
    t.put("enemy_speeches", {n: band(speeches[n]) for n in range(1, 227) if speeches[n]})

    b = t.read("battle")
    item, who, tech, number = b"\x1f", b"\x11", b"\x12\0", b"\x0f"
    def message(n, *parts):
        """The official words with the SNES codes where it has its tags."""
        out = b""
        for piece in re.split(r"(<\w+>)", b[n]):
            if piece == "<NAME_TEC>": out += tech
            elif piece == "<NAME_CNO>": out += who
            elif piece == "<NAME_ITM>": out += item
            elif piece == "<NUMBER>": out += number
            else: out += b"".join(bytes([SPACE]) if c == " " else bytes([codes[c]]) for c in piece)
        return out + EMPTY
    t.put("battle_messages", {0: message(37), 1: message(38), 2: message(39), 3: message(40), 4: message(41), 5: message(42), 6: message(43),
                              7: message(44), 8: message(45), 9: message(49), 13: message(47)})

    titles = t.read("ev_title")[:26]
    start, menu = t.read("start"), t.read("menu")
    t.put("menu_chapter_names", dict(enumerate(titles + [start[14]])), TITLE_DOTS, centred=True)
    t.put("menu_era_names", {1: menu[42], 2: menu[41], 3: menu[43], 4: menu[39], 5: menu[40], 7: menu[194]}, 80, centred=True)

    # The same names once more, for the page of the quick save.
    for section, names in ("pause_chapters", "menu_chapter_names"), ("pause_eras", "menu_era_names"):
        old = game.data(section)
        rows = [bytes(b).split(EMPTY)[0] for b in game.blocks(names)[:len(old) // (2 * STORY_NAME)]]
        if max(map(len, rows)) > STORY_NAME: raise SystemExit("a chapter's name is too long for the quick save")
        game.change(section, b"".join(struct.pack(f"<{STORY_NAME}H", *r, *[0xFFFF] * (STORY_NAME - len(r))) for r in rows))
    bad_ending(game)

    # Only the settings that the DS version has too.
    t.put("menu_setting_help", {1: menu[86], 2: menu[97], 3: menu[89], 5: menu[87], 6: menu[93], 7: menu[91], 8: menu[96], 9: menu[92], 11: menu[88]})
    # The box of the two battle modes has four lines.
    mode = lambda n: b"\5".join(t.code(x) for x in wrapped(t, start[n].replace("\\", " "), MODE_DOTS)) + EMPTY
    t.put("menu_notices", {0: two_lines(t, menu[141].replace("\\", " ")), 1: mode(82), 2: mode(83),
                           3: two_lines(t, menu[169], 80), 6: menu[76].rstrip(":")})

    kinds = game.blocks("menu_item_kinds")
    official = {codes_of(codes, old): t.code(new) + EMPTY for old, new in (("WEAPON", menu[57]), ("ARMOR", menu[59]), ("HELMET", menu[58]), ("ACCESSORY", menu[60]),
                                                                         ("ITEM", b[3]))}
    game.change_blocks("menu_item_kinds", [official[bytes(k).rstrip(b"\0")] for k in kinds])
    # The equipment screen's line has ten cells, 0xFF for an empty one.
    old = game.data("menu_place_names")
    helmet, helm = b"\xff\xff" + codes_of(codes, "Helmet") + b"\xff\xff", b"\xff\xff\xff" + t.code(menu[58]) + b"\xff\xff\xff"
    if old.count(helmet) != 1: raise SystemExit("the equipment's places are not as expected")
    game.change("menu_place_names", old.replace(helmet, helm))
    labels(game, codes, menu, ds.lines("sfc_btl", "small"))
    chests(t, codes)
    return t.kept


def bad_ending(game):
    """The words of the ending in which Lavos wins. Here they are in the SNES scene's letters, which have no comma: it is the
    full stop made longer, for a code that has no letter."""
    comma, stop, first = 0x5C, 0x5B, ord("A")
    tiles, widths = bytearray(game.data("scene_letter_tiles")), bytearray(game.data("scene_letter_widths"))
    dots = bytearray(game.data("scene_letter_pictures"))
    at = lambda tile: tile * 64
    below = lambda code: at(tiles[code - first] + 0x10)
    if any(dots[at(tiles[comma - first]):at(tiles[comma - first]) + 64] + dots[below(comma):below(comma) + 64]): raise SystemExit("the place for the comma is taken")
    picture = dots[below(stop):below(stop) + 64]
    if any(picture[:40]) or picture[40:48] != picture[48:56]: raise SystemExit("the full stop is not as expected")
    dots[below(comma):below(comma) + 64] = picture[:56] + picture[48:56]        # two dots wide and three high
    widths[comma - first] = widths[stop - first]
    text = game.data("future_text")
    if text.count(b"BUT[[[") != 1: raise SystemExit("the bad ending's words are not as expected")
    game.change("scene_letter_pictures", dots); game.change("scene_letter_widths", widths)
    game.change("future_text", text.replace(b"BUT[[[", b"IN THE END" + bytes([comma])))


def labels(game, codes, menu, battle):
    """The windows' small words, which are in the menus' own letters, a cell each (0xFF: an empty one): each in its old place."""
    cells = lambda text: codes_of(codes, text).replace(bytes([SPACE]), b"\xff").replace(bytes([codes[":"]]), COLON)
    texts = game.blocks("menu_texts")
    def swap(number, old, new):
        if texts[number].count(old) != 1: raise SystemExit(f"menu text {number} is not as expected")
        texts[number] = texts[number].replace(old, new.ljust(len(old), b"\xff"))
    hash_sign = b"\xee\xef"
    needed = menu[83].strip()
    # The abilities. No version has Strength and Accuracy short; these are shortened as the others are.
    blanks = lambda n: b"\x08" + bytes([n])
    swap(3, codes_of(codes, "PWR."), codes_of(codes, "STR."))
    swap(3, codes_of(codes, "HIT") + blanks(4), codes_of(codes, "ACC.") + blanks(3))
    texts[3] = replaced(texts[3], codes_of(codes, "M DEF."), codes_of(codes, "MAG. DEF."))
    swap(12, cells("Organize"), cells(menu[67]))
    swap(32, codes_of(codes, "MP Used"), cells(menu[82]))
    swap(33, codes_of(codes, "Skill Pts") + b"\1" + codes_of(codes, "Need"), cells(needed) + b"\1" + b"\xff" * 4)       # the number stays below
    swap(34, codes_of(codes, "Can be used ") + b"\1" + codes_of(codes, "by") + COLON, cells(menu[76]))
    swap(60, hash_sign + cells("Owned"), cells(menu[68]))
    swap(60, hash_sign + cells("Equipped"), cells(menu[75]))
    game.change_blocks("menu_texts", texts)

    heads = game.data("technique_headings")
    for old, new in ("Double Technique", battle[13]), ("Triple Technique", battle[14]):
        a = b"\x5b" + cells(old) + b"\x5c"
        if heads.count(a) != 1: raise SystemExit("the techniques' headings are not as expected")
        heads = heads.replace(a, (b"\x5b" + cells(new) + b"\x5c").ljust(len(a), b"\xff"))
    game.change("technique_headings", heads)


def replaced(text, old, new):
    if text.count(old) != 1: raise SystemExit("a menu text is not as expected")
    return text.replace(old, new)


def codes_of(codes, text): return bytes(SPACE if c == " " else codes[c] for c in text)


def wrapped(t, text, room):
    out = [""]
    for w in text.split():
        longer = f"{out[-1]} {w}".strip()
        if t.dots(t.code(longer)) > room: out.append(w)
        else: out[-1] = longer
    if len(out) > 4: raise SystemExit("a battle mode's words are too long")
    return out


def two_lines(t, text, room=LINE_DOTS):
    """The words on two lines, the first as long as the second or longer."""
    words, best = text.split(), None
    for n in range(1, len(words)):
        a, b = t.code(" ".join(words[:n])), t.code(" ".join(words[n:]))
        if t.dots(a) <= room and t.dots(b) <= room and (best is None or max(t.dots(a), t.dots(b)) < max(map(t.dots, best))): best = a, b
    return best[0] + b"\5" + best[1] + EMPTY


def chests(t, codes):
    """An item, money, nothing: on the window's second line, around the middle of the SNES words."""
    old = t.game.blocks("chest_texts")
    s = t.read("system")
    def of(n, line, value, dots):
        text = s[line].split("\\", 1)[1]
        a, b = (re.split(r"<\w+>", text) + [""])[:2]
        a, b = (b"".join(bytes([SPACE]) if c == " " else bytes([codes[c]]) for c in x) for x in (a, b))
        inserts = lambda x: t.dots(x) + sum(SNES_ITEM if c == 0x1F else 28 if c == 0x0E else 0 for c in x)
        words = t.game.blocks("text_common_words")
        middle = middle_of(spots_of(old[n], words, inserts)[0][1])
        return b"\5" + t.gap(middle - (t.dots(a) + dots + t.dots(b)) / 2) + a + value + b + EMPTY
    t.game.change_blocks("chest_texts", [of(0, 9, b"\x1f", OFFICIAL_ITEM), of(1, 11, b"\x0e", 28), of(2, 10, b"", 0)])
