"""The DS version's items. A number there is a kind, four bits, and a place among those of the kind. The first of each kind are the
SNES game's; those behind them are new and get the numbers from FIRST on, kind by kind."""
KINDS = [(111, 0x00, 90, 11), (50, 0x5A, 33, 7), (39, 0x7B, 25, 4), (59, 0x94, 40, 9), (43, 0xBC, 20, 13), (45, 0xCF, 25, 12)]
#         places there, the SNES number of the first, how many the SNES has, how many are new
FIRST = 256


class Items:
    def __init__(self):
        self.new, at = [], 0                    # for each new one: its kind, its place there, and among the names of all
        for kind, (places, _, there, more) in enumerate(KINDS):
            self.new += [(kind, there + n, at + there + n) for n in range(more)]
            at += places
        self.numbers = {kind << 12 | place: FIRST + n for n, (kind, place, _) in enumerate(self.new)}

    def number(self, code):
        if code in self.numbers: return self.numbers[code]
        kind, place = code >> 12, code & 0xFFF
        if kind >= len(KINDS) or place >= KINDS[kind][2]: raise SystemExit(f"no item {code:04X}")
        return KINDS[kind][1] + place if place else 0
