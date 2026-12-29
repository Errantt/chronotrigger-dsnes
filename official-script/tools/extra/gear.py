"""The DS version's own items: what they are, what they do, how they look in a battle, their words and the shops that sell them.

The program's tables are the SNES game's with more rows, some of them with the fields apart; `at` says where each begins."""
import re, struct
from convert.battle_attacks import effect
from convert.items import ANSWERS, GIVES_STATE, NONE, RAISES, fighter_field
from other_texts import EMPTY, MENU_DOTS, SPACE, Texts
from patch_script import CODES
from .items import FIRST, KINDS

ARM9 = dict(weapon=0x60AA8, armour=0x606EC, helmet=0x60450, accessory=0x60588, used=0x60110, weapon_does=0x6087C, armour_does=0x5FD74,
            helmet_does=0x5FCFC, accessory_does=0x60024, used_does=0x5FEB0, raises=0x5FB94, effects=0x60324)
OVERLAY3 = dict(weapon_looks=0x6FEC0, item_looks=0x6F7AC, sounds=(0x6F6CC, 0x6F73C))
WEAPON_COLOUR_SETS, SHOP_WARES, SHOP_ROW = 0x1E364, 0x35F84, 20
OLD, SHOPS = 242, 28
RAISES_THERE, EFFECTS_THERE, OLD_EFFECTS = 29, 59, 57
LAST_MAGIC_FIGURE = 0x15, 21                    # an added effect that the SNES game has not: its number there, and EffectKind
WEAPON, ARMOUR, HELMET, ACCESSORY, USED, KEY = range(6)
LOOK, CHARACTER = "4H3Bx", "2B4H7BB2x2I3B5B3B2B4Bx2H7B7B2BH"


def section(game, name, size, data):
    """Changed as a whole, the size of a row with it."""
    for s in game.sections:
        if s[1] == name: s[2], s[3], s[4] = size, len(data) // size, bytes(data)


def rows(game, name, form): return [struct.unpack("<" + form, game.data(name, 0)[at:at + struct.calcsize("<" + form)])
                                    for at in range(0, len(game.data(name, 0)), struct.calcsize("<" + form))]


class Gear:
    def __init__(self, game, program, items):
        self.game, self.program, self.new, self.items = game, program, items.new, items
        self.arm9, self.ov3 = program.arm9, program.overlay(3)

    def there(self, name, size, place): return self.arm9[ARM9[name] + size * place:][:size]
    def of(self, *kinds): return [(kind, place) for kind, place, _ in self.new if kind in kinds]
    def behind(self, name, form, more):
        self.game.change(name, self.game.data(name, 0) + b"".join(struct.pack("<" + form, *row) for row in more), 0)
    def by_number(self, name, more):
        """For a table that goes by an item's number: nothing between the old ones and the new."""
        size = next(s[2] for s in self.game.sections if s[1] == name)
        self.game.change(name, self.game.data(name, 0) + bytes(size * (FIRST - OLD)) + b"".join(more), 0)

    def effect_of(self, number): return self.there("effects", 3, number)

    def facts(self):
        out = []
        for kind, place, _ in self.new:
            strength = extras = bonus = wearers = price = flags = 0
            if kind in (WEAPON, ARMOUR, HELMET):
                name = ("weapon", "armour", "helmet")[kind]
                flags, _, price, wearers, extras, bonus, _ = struct.unpack("<BBHBBBB", self.there(name, 8, place))
                strength = self.there(name + "_does", 5 if kind == WEAPON else 3, place)[0]
            elif kind == ACCESSORY:
                flags, _, price, wearers, _ = struct.unpack("<BBHBB", self.there("accessory", 6, place))
                _, starts, which, _ = self.there("accessory_does", 4, place)
                extras = which if starts & RAISES else 0
            elif kind == USED: flags, _, price = struct.unpack("<BBH", self.there("used", 6, place)[:4])
            else: flags = 0x1C                      # as the SNES game's: of the story, a key item, not for sale
            out.append(struct.pack("<H6B", price, flags, wearers, extras, strength, bonus & 0x0F, bonus & 0xF0))
        self.by_number("item_facts", out)
        self.behind("figure_raises", "2B", [self.there("raises", 2, n) for n in range(22, RAISES_THERE)])

    def records(self):
        self.behind("weapon_records", "3B", [(power, chance, number) for power, _, chance, number, _ in
                                             (self.there("weapon_does", 5, place) for _, place in self.of(WEAPON))])
        worn = []
        for kind, place in self.of(ARMOUR, HELMET):
            defence, number, does = self.there("armour_does" if kind == ARMOUR else "helmet_does", 3, place)
            worn.append((defence, fighter_field(self.effect_of(number)[0]), self.effect_of(number)[1]) if does else (defence, NONE, 0))
        self.behind("armour_records", "3B", worn)
        worn = []
        for _, place in self.of(ACCESSORY):
            uses, starts, which, value = self.there("accessory_does", 4, place)
            gives = starts & GIVES_STATE and not uses & ANSWERS
            worn.append((which if gives else NONE, value if gives else 0, which if starts & RAISES else 0, value if uses & ANSWERS else 0))
        self.behind("accessory_records", "4B", worn)
        used = []
        for kind, place in self.of(USED, KEY):
            does, first, second, third = self.there("used_does", 4, place) if kind == USED else bytes(4)
            reach = self.there("used", 6, place)[4] if does else 0
            gives, cures = does & 0x40 and not does & 0x80, does & 0x04
            used.append((does, 0 if gives else first, 0 if gives else second, 0 if gives else third & 0x3F, bool(cures and third & 0x80),
                         bool(cures and third & 0x40), first if gives else NONE, second if gives else 0, reach))
        self.behind("item_uses", "9B", used)
        added = []
        for number in range(OLD_EFFECTS, EFFECTS_THERE):
            kind, first, second = self.effect_of(number)
            added.append((LAST_MAGIC_FIGURE[1], 0, 0, second, 0, NONE, 0) if kind == LAST_MAGIC_FIGURE[0] else effect(kind, first, second))
        self.behind("added_effects", "7B", added)

    def looks(self):
        """The DS version's numbers of pictures, colours and frames are its own; what each stands for is told by the items that
        both have."""
        old = rows(self.game, "weapon_looks", 3 * LOOK)
        at = lambda n: self.ov3[OVERLAY3["weapon_looks"] + 3 * n:][:3]
        pictures, colours, frames = {}, {}, {}
        def learn(where, key, value):
            if where.setdefault(key, value) != value: raise SystemExit(f"the DS version's looks are not as expected: {key}")
        looks = [row[7 * n:7 * n + 7] for row in old for n in range(3)]
        for n, (_, layouts, colour, frame, one, two, _) in enumerate(looks):
            if not (one or two): continue         # a weapon that nobody has
            a, b, c = at(n); learn(pictures, a, (layouts, one, two)); learn(colours, b, colour); learn(frames, c, frame)
        new = []
        for _, place in self.of(WEAPON):
            new.append(())
            for look in range(3):
                a, b, c = at(3 * place + look)
                new[-1] += 0, pictures[a][0], colours[b], frames[c], *pictures[a][1:], NONE
        self.behind("weapon_looks", 3 * LOOK, new)

        old = rows(self.game, "item_looks", LOOK)
        at = lambda n: self.ov3[OVERLAY3["item_looks"] + 5 * n:][:5]
        same = {at(n): row for n, row in reversed(list(enumerate(old[:KINDS[USED][2]])))}
        self.behind("item_looks", LOOK, [same[at(place)] for _, place in self.of(USED)])

        weapons = [place for _, place in self.of(WEAPON)]
        one, two = OVERLAY3["sounds"]
        self.behind("weapon_sounds", "2B", [(self.ov3[one + n], self.ov3[two + n]) for n in weapons])
        sets, theirs = self.program.overlay(4)[WEAPON_COLOUR_SETS:], self.program.unpacked("PS_BIN/WeaponColor.bin")
        known = {sets[n]: row for n, row in enumerate(rows(self.game, "weapon_colours", "3H"))}
        self.behind("weapon_colours", "3H", [known.get(sets[n]) or struct.unpack_from("<3H", theirs, 6 * sets[n]) for n in weapons])

    def words(self, ds):
        game, names, helps, short = self.game, ds.lines("item"), ds.lines("item_mes"), ds.lines("item_sub")
        t = Texts(game, ds, CODES)
        full, texts, kinds = game.blocks("item_full_names"), game.blocks("menu_item_help"), game.blocks("menu_item_kinds")
        rows_of = bytearray(game.data("item_names"))
        wearers = {row[2]: n for n, row in reversed(list(enumerate(rows(game, "item_facts", "H6B")[:KINDS[ARMOUR][1]])))}
        facts = rows(game, "item_facts", "H6B")
        picture = lambda number: rows_of[11 * number]
        for blocks in (full, texts, kinds): blocks += [EMPTY] * (FIRST - OLD)
        rows_of += b"\xFF" * (11 * (FIRST - OLD))
        for n, (kind, place, at) in enumerate(self.new):
            like = KINDS[kind][1] + 1 if kind != WEAPON else wearers.get(facts[FIRST + n][2], 1)
            name = bytes(SPACE if c == " " else CODES[c] for c in names[at].replace("★", "").strip())
            full.append(name + EMPTY)
            rows_of += bytes([picture(like)]) + name[:10].ljust(10, b"\xFF")
            kinds.append(kinds[like])
            text = t.line(helps[at], MENU_DOTS) if "<" not in helps[at] else None
            if text is None:                        # its shorter words, as add_texts has them
                parts = [t.code(re.sub(r"<ICON_(\w+)>", lambda m: m[1].lower(), x.replace("↑", "+"))) for x in short[at].split("\\")]
                text = parts[0] + b"".join(bytes([SPACE]) * (3 if CODES["A"] <= b[0] <= CODES["Z"] else 1) + b for b in parts[1:]) + EMPTY
                print("  shorter words:", names[at], "|", short[at].encode("ascii", "replace").decode())
            texts.append(text)
        game.change_blocks("item_full_names", full); game.change_blocks("menu_item_help", texts)
        game.change_blocks("menu_item_kinds", kinds); game.change("item_names", rows_of)

    def shops(self):
        wares, there = [], self.program.overlay(12)
        for n in range(SHOPS):
            codes = struct.unpack_from(f"<{SHOP_ROW}H", there, SHOP_WARES + 2 * SHOP_ROW * n)
            codes = codes[:codes.index(0)] if 0 in codes else codes
            wares.append([self.items.number(c) for c in codes])
        old = [list(b).copy() for b in self.game.blocks("menu_shop_wares", 0)]
        old = [b[:b.index(0)] if 0 in b else b for b in old]
        for n, b in enumerate(old):
            if b != wares[n]: print("  shop", n, "sells there", wares[n], "and here", b)
        self.game.change_blocks("menu_shop_wares", [struct.pack(f"<{len(b)}H", *b) for b in old + wares[len(old):]], 0)

    def wider(self):
        """Where an item's number was a byte in a record."""
        loot = rows(self.game, "enemy_loot", "HH3Bx")
        section(self.game, "enemy_loot", 10, b"".join(struct.pack("<4HBx", *row) for row in loot))
        people = rows(self.game, "start_characters", CHARACTER)
        section(self.game, "start_characters", 72, b"".join(struct.pack("<" + CHARACTER.replace("4Bx2H", "x4H2H"), *row) for row in people))
        orders = rows(self.game, "show_orders", "6B")
        section(self.game, "show_orders", 24, b"".join(struct.pack("<5BxH", *row) for row in orders))

    def add(self, ds):
        self.facts(); self.records(); self.looks(); self.words(ds); self.shops(); self.wider()
