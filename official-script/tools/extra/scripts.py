"""The event scripts of the DS version's own places. They stay in the DS version's form, in which some numbers are wider than in the
SNES game's scripts (src/field/field_events.h, `script_wide`), as jumps are a byte long and nothing can be moved. What an operand means
is made the port's: the lists of texts, the items, and the game's memory."""
import struct
from convert import field_scripts as snes
from patch_script import tests_of

LENGTHS = {0x3A: 3, 0x3D: 3, 0x3E: 3, 0x45: 3, 0x46: 3, 0x48: 4, 0x49: 4, 0x4A: 4, 0x4B: 5, 0x4C: 4, 0x4D: 4, 0x6E: 5, 0x70: 3, 0x74: 3,
           0x78: 3, 0x79: 7, 0x83: 4, 0x85: 4, 0x86: 4, 0x93: 2, 0x9B: 3, 0xA2: 7, 0xA3: 3, 0xA4: 2, 0xA5: 2, 0xB8: 2, 0xBB: 3, 0xBE: 8,
           0xBF: 2, 0xC0: 4, 0xC1: 3, 0xC2: 3, 0xC3: 4, 0xC4: 4, 0xC9: 4, 0xCA: 3, 0xCB: 3, 0xD5: 4, 0xD7: 4, 0xFB: 1, 0xFC: 2, 0xFD: 2,
           **{c: 6 for c in range(0xDC, 0xE3)}}
JUMP_AT = {**snes.JUMP_AT, 0x6E: 4, 0x79: 6, 0xA4: 1, 0xA5: 1, 0xC9: 3}
SET_TEXT, ASK, ITEM_AT = 0xB8, (0xC0, 0xC3, 0xC4), {0xC9: 1, 0xCA: 1, 0xCB: 1, 0xD5: 2, 0xD7: 1}
SHOW = (0xBB, 0xC1, 0xC2)
# The game's memory: the SNES address of each number that the scripts of these places use.
MEMORY = {0x15: 0x7E027E, 0x17: 0x7E028F, 0x1B: 0x7E0294, 0x1F: 0x7E029F, 0x2D: 0x7E2980, 0x03: 0x7E0105, 0x05: 0x7E0110, 0x12: 0x7E01FA, 0x20: 0x7E02A1, 0x2A: 0x7E2600, 0x2B: 0x7E2700, 0x2C: 0x7E2800, 0x2E: 0x7E2990,
          0x2F: 0x7E2A21, 0x3A: 0x7E1DF9, 0x47: 0x7E1D2A, 0x48: 0x7E1D37}
NOWHERE = 0x7E0350                              # nobody reads it: for the DS version's own settings


def length(s, at):
    c = s[at]
    if c == 0x4E: return 3 + struct.unpack_from("<H", s, at + 3)[0]
    if c == 0x2E and s[at + 1] >> 4 == 8: return 4
    if c == 0x88 and s[at + 1] >> 4 == 8: return 3
    return LENGTHS.get(c) or snes.length(s, at)


def commands_of(s, objects):
    ways, found = [struct.unpack_from("<H", s, at)[0] for at in range(0, objects * 32, 2)], set()
    while ways:
        at = ways.pop()
        while at not in found and at < len(s):
            found.add(at); c = s[at]
            if c == snes.FORWARD: at += 1 + s[at + 1]
            elif c == snes.BACK: at += 1 - s[at + 1]
            else:
                if c in JUMP_AT: ways.append(at + JUMP_AT[c] + s[at + JUMP_AT[c]])
                at += length(s, at)
    return sorted(found)


def memory(number, which):
    """Two bytes for what it is and which of them: six bits and ten."""
    try: what, first = struct.unpack("<BH", snes.memory(MEMORY[number] + which))
    except (KeyError, ValueError): what, first = struct.unpack("<BH", snes.memory(NOWHERE)); print(f"  a script reaches for {number:02X}:{which:02X}")
    return struct.pack("<H", what << 10 | first)


def converted(block, list_of, item_of):
    """The script, and for each text it asks with the first line of the answers and the last."""
    s, asked, lists = bytearray(block[1:]), {}, set()
    found = commands_of(s, block[0])
    for at in found:
        c = s[at]
        if c == SET_TEXT: s[at + 1] = list_of(s[at + 1]); lists.add(s[at + 1])
        elif c in ITEM_AT:
            a = at + ITEM_AT[c]; s[a:a + 2] = struct.pack("<H", item_of(struct.unpack_from("<H", s, a)[0]))
        elif 0x48 <= c <= 0x4E: s[at + 1:at + 3] = memory(s[at + 1], s[at + 2])
    for at in found:
        if s[at] in ASK and len(lists) == 1:
            asked[min(lists), struct.unpack_from("<H", s, at + 1)[0]] = (s[at + 3] >> 2 & 3, s[at + 3] & 3)
    return bytes([block[0]]) + bytes(s), asked


def choices(block):
    """The same of a script in the SNES game's form."""
    s, asked = block[1:], {}
    found = snes.commands_of(s, block[0]); lists = {s[at + 1] for at in found if s[at] == SET_TEXT}
    for at in found:
        if s[at] in ASK and len(lists) == 1: asked[min(lists), s[at + 1]] = (s[at + 2] >> 2 & 3, s[at + 2] & 3)
    return asked


def answers_moved(block, moved):
    """The script with the lines the answers stand on now, in its questions and in the tests behind them."""
    s = bytearray(block[1:]); found = commands_of(s, block[0])
    lists = {s[at + 1] for at in found if s[at] == SET_TEXT}
    tests, moves = tests_of(bytes(s), block[0], length, JUMP_AT), {}
    for at in found:
        if s[at] in ASK and len(lists) == 1:
            key = min(lists), struct.unpack_from("<H", s, at + 1)[0]
            if key in moved:
                moves[at] = moved[key][0] - (s[at + 3] >> 2 & 3)
                s[at + 3] = s[at + 3] & 0xF0 | moved[key][0] << 2 | moved[key][1]
    for at, questions in tests.items():
        by = {moves.get(q, 0) for q in questions}
        if len(by) > 1: raise SystemExit(f"the test at {at} is for questions that moved differently")
        s[at + 1] += by.pop() if by else 0
    return bytes([block[0]]) + bytes(s)


def check_answers(before, after):
    """Every answer still leads where it did in the DS version's script. Returns how many tests there are."""
    a, b, tests = before[1:], after[1:], 0
    wanted, now = (tests_of(s, before[0], length, JUMP_AT) for s in (a, b))
    if wanted != now: raise SystemExit("a script goes other ways")
    for at, questions in wanted.items():
        tests += 1
        for q in questions:
            head = [0, 0] if q is None else [s[q + 3] >> 2 & 3 for s in (a, b)]
            if a[at + 1] - head[0] != b[at + 1] - head[1]: raise SystemExit(f"the test at {at} looks for another answer of the question at {q}")
    return tests
