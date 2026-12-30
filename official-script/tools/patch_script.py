"""Put the English dialogue of the DS version (USA, En/Fr) into a copy of the port's game.dat, re-wrapped for its four-line window.

  python -I patch_script.py <DS dump> <original game.dat> <new game.dat>            all dialogue
  python -I patch_script.py <DS dump> <original game.dat> <new game.dat> --opening  only Crono's house
  python -I patch_script.py <DS dump> <original game.dat> --check-all               convert every line, write nothing

With --snes-width behind it all, the menus' letters stay as wide as on the SNES (names then in the dialogue's letters).
The originals are only read. All the files are the player's own; the result holds Square's text, so never share it.
"""
import json, re, struct, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
sys.path.append(str(Path(__file__).resolve().parents[2] / "native/ct/tools"))
from convert.field_scripts import BACK, FORWARD, FUNCTIONS, JUMP_AT, SET_TEXT, commands_of, length
from gamedat import GameDat
from dsmsg import DsTexts
from snes_rows import SNES_ITEM, middle_of, spots_of
from hand_fixes import FIXES, CHOICES, DS_BUTTONS, PLACED_PAGES, PLACED_ROWS, TOUCH_BYTES
from other_texts import add_texts
from narrow_letters import add_narrow_letters
from light_badge import add_light_badge
from end_picture import add as add_end_picture

FILES = ("msg04 cmes2 mesi0 mess0 mesk3 mesk2 cmes0 cmes1 cmes4 mest0 mest1 mest2 mest3 mest4 mest5 kmes0 kmes1 kmes2 "
         "msg01 msg03 mesk0 mesk1 mesk4 msg02 cmes3 cmes5").split()
LINES, RIGHT, LEFT, INDENT = 4, 240, 8, 20      # the window: its lines, where the widest SNES line ends, the two margins
NOTE = 0xEE
CHOICE_COMMANDS = 0xC0, 0xC3, 0xC4
TEST, OTHER_RESULTS = 0x1A, (0x19, 0x1C)        # goes on if the answer stands on this line; what else a script can test there (event_values.c)
CENTRED = 0x10                                  # the fork's own code: the rest of the line around the middle of the window (text_codes.c)
ENDS = (0xDE, 0xDF, 0xE8, 0xE2, 0xF1, NOTE)      # ! ? . ” … ♪
SPACE, DASH, NAME_DOTS, ITEM_DOTS = 0xEF, 0xF4, 40, 80      # F4 has no letter in the SNES font; the dash goes there
CODES = {**{chr(65+i): 0xA0+i for i in range(26)}, **{chr(97+i): 0xBA+i for i in range(26)}, **{str(i): 0xD4+i for i in range(10)},
         **dict(zip("!?/", (0xDE, 0xDF, 0xE0))), ":": 0xE3, "&": 0xE4, "(": 0xE5, ")": 0xE6, "'": 0xE7, ".": 0xE8, ",": 0xE9,
         "=": 0xEA, "-": 0xEB, "+": 0xEC, "%": 0xED, "♪": 0xEE, "…": 0xF1, "#": 0xF3, "—": DASH}
BUTTON = bytes(CODES[c] for c in "Button")       # "A Button:" is nobody who speaks
NAMES = {n: 0x13+i for i, n in enumerate("NAME_CRO NAME_MAR NAME_LUC NAME_ROB NAME_FRO NAME_AYL NAME_MAG NICK_CRO NAME_PT1 NAME_PT2 NAME_PT3".split())}
NAMES |= {"NAME_ITM": 0x1F, "NAME_SIL": 0x20}
TOKEN = re.compile(r"<WAIT>(\w+)</WAIT>|<(/?[A-Z_]+\d*)>|(\\)|( +|\u3000+)|([^<\\ \u3000]+)")


class Cannot(Exception): pass


def codes_of(old):
    """The SNES text's own number and pause codes, in order."""
    i, waits, numbers = 0, [], []
    while i < len(old) and old[i]:
        c = old[i]; i += 1
        if c == 3:
            if old[i] == 0: break
            waits.append(old[i])
        elif 13 <= c <= 15: numbers.append(c)
        if c in (1, 2, 3, 0x12): i += 1
    return waits, numbers


class Converter:
    """Words are lists of byte codes; a page is a list of the official lines, each a list of words."""
    def __init__(self, game, official_dots):
        self.widths, self.official_dots, self.item = game.data("text_glyph_widths"), official_dots, ITEM_DOTS
        self.speakers = []                      # the first words of what somebody says, by themselves (`speaks`)
        self.answers_moved = None               # where the last line's answers stand, if not where the scripts have them

    def dots(self, word):
        n = i = 0
        while i < len(word):
            c = word[i]; i += 1
            if c == 3: i += 1
            elif c == DASH: n += 12
            elif c >= 0xA0: n += self.widths[c]
            elif c == 0x1F: n += self.item
            elif 13 <= c <= 15: n += 28
            else: n += NAME_DOTS
        return n

    def long(self, line): return sum(map(self.dots, line)) + 4 * max(0, len(line) - 1)

    def parse(self, text, old):
        waits, numbers = codes_of(old)
        official_waits = [int(x, 16) for x in re.findall(r"<WAIT>(\w+)</WAIT>", text)]
        if len(waits) == len(official_waits): official_waits = waits      # the scenes move to the SNES game's timing
        official_waits, numbers, quote = iter(official_waits), iter(numbers), False
        pages, page, word = [], None, []
        def new(): return {"lines": [[]], "centre": False, "placed": False, "answers": {}, "end": None, "wait": None}
        def end_word():
            nonlocal word
            if word == [NOTE] and target()[-1]: target()[-1][-1] += [SPACE, NOTE]      # a note stays with the word before it
            elif word: target()[-1].append(word)
            word = []
        def target(): return page["answers"][answer] if answer else page["lines"]
        page, answer = new(), None
        for m in TOKEN.finditer(text.replace("...", "…")):
            wait, tag, line, space, plain = m.groups()
            if wait:
                n = next(official_waits)
                rest = text.replace("...", "…")[m.end():]
                if re.match(r"\\*(<AUTO_|$)", rest): page["wait"] = n        # at the end of a page
                else: word += [3, n]
            elif line:
                end_word(); target().append([])
            elif space: end_word()
            elif plain:
                for ch in plain:
                    if ch == '"': quote = not word or not quote; word.append(0xE1 if quote else 0xE2)      # before a word one always opens: each paragraph has its own
                    elif ch in CODES: word.append(CODES[ch])
                    elif ch == "*": word.append(CODES["-"])
                    elif ch == ";": word.append(CODES[","])
                    else: raise Cannot(f"no letter for {ch!r}")
            elif tag in NAMES: word.append(NAMES[tag])
            elif tag == "NUMBER":
                n = next(numbers, None)
                if n is None: raise Cannot("one number more than the SNES text")
                word.append(n)
            elif tag in ("PAGE", "AUTO_PAGE", "AUTO_END"):
                end_word(); page["end"] = tag; pages.append(page); page = new()
                if tag == "AUTO_END": break
            elif tag == "CT": page["centre"] = True
            elif re.fullmatch(r"C\d", tag): end_word(); answer = int(tag[1]); page["answers"][answer] = [[]]
            elif re.fullmatch(r"/C\d", tag): end_word(); answer = None
            elif re.fullmatch(r"S\d+|/?CE", tag): end_word()                 # spaces between columns
            else: raise Cannot(f"does not know <{tag}>")
        end_word()
        if any(page["lines"]) or page["answers"] or not pages: page["wait"] = None; pages.append(page)
        for p in pages:
            while p["lines"] and not p["lines"][-1]: p["lines"].pop()
            if not p["centre"]:
                while p["lines"] and not p["lines"][0]: p["lines"].pop(0)
        return pages

    def wrap(self, words, room):
        out = [[]]
        for w in words:
            if self.dots(w) > room: raise Cannot("a word is wider than the window")
            if out[-1] and self.long(out[-1] + [w]) > room: out.append([])
            out[-1].append(w)
        return [x for x in out if x]

    def paragraphs(self, lines):
        """The official lines joined again where a sentence runs on; a line that ends with one, or a short heading, stands."""
        out, before = [], None
        for line in lines:
            runs_on = before and line and before[-1][-1] not in ENDS and (
                0xBA <= line[0][0] <= 0xD3 or self.long(before) > self.official_dots * .5)
            if runs_on: out[-1] = out[-1] + line
            else: out.append(line)
            before = line
        return out

    def centred(self, lines, room):
        """The official lines if they fit; else each paragraph in as few lines as it takes, all about as long."""
        if all(self.long(x) <= room for x in lines): return lines
        rows = []
        for p in self.paragraphs(lines):
            best = self.wrap(p, room) or [[]]
            for narrower in range(room, 0, -4):
                try: tried = self.wrap(p, narrower) or [[]]
                except Cannot: break
                if len(tried) > len(best): break
                best = tried
            rows += best
        return rows

    def in_the_middle(self, lines, spot):
        """A page that the DS version has centred: from the SNES game's row on, each line around the middle of the window."""
        rows = self.centred([x for x in lines if x], RIGHT - LEFT)
        if len(rows) > LINES: raise Cannot("a centred text is too long")
        return [[]] * min(spot[0], LINES - len(rows)) + [[[CENTRED] + r[0]] + r[1:] for r in rows]

    def placed(self, lines, spot):
        """A page where the SNES game has its own: from the same row on, and to the left or around the same middle as there."""
        above, there = spot
        lines, room = [x for x in lines if x], RIGHT - LEFT
        starts, middle = [x for x, _ in there], middle_of(there)
        in_middle = any(x not in (0, INDENT - LEFT) for x in starts) or len(there) == 1 and starts[0] and abs(middle - room / 2) < 12
        if in_middle:
            rows = self.centred(lines, room)
            widest = max(map(self.long, rows))
            middle = min(max(middle, widest / 2), room - widest / 2)
            in_line = len(there) > 1 and len(set(starts)) == 1
            at = [middle - (widest if in_line else self.long(r)) / 2 for r in rows]
        else:
            rows = self.centred(lines, room - max(starts))
            at = [starts[0]] + [starts[min(1, len(starts) - 1)]] * (len(rows) - 1)
        if len(rows) > LINES: raise Cannot("a placed text is too long")
        return [[]] * min(above, LINES - len(rows)) + [moved(r, x) for r, x in zip(rows, at)]

    def fit(self, lines, room, most):
        """The official lines as pages of at most so many lines: with its paragraphs if they fit, else run together."""
        kept = [w for p in self.paragraphs(lines) for w in (self.wrap(p, room) or [[]])]
        if len(kept) <= most: return [kept]
        words, pages = [w for line in lines for w in line], []
        while words:
            rows = self.wrap(words, room)
            if len(rows) <= most: pages.append(rows); break
            fits = sum(map(len, rows[:most]))
            stops = [n for n in range(1, fits + 1) if words[n-1][-1] in ENDS
                     and n > sum(map(len, rows[:1]))]                        # after a sentence, but not after one line
            if not stops: stops = [n for n in range(1, fits + 1) if words[n-1][-1] in ENDS]
            if stops: cut = stops[-1]
            elif len(rows) > most + 1: cut = fits
            elif most > 1: cut = sum(map(len, rows[:most-1]))               # two lines on the next page, not one
            else: cut = min(range(1, fits + 1), key=lambda n: abs(self.long(words[:n]) - self.long(words[n:])))
            pages.append(self.wrap(words[:cut], room)); words = words[cut:]
        return pages

    def speaks(self, line):
        """Whether somebody begins to speak in an official line: a name and a colon."""
        if not any(w[-1] == CODES[":"] for w in line[:3]) or bytes(line[1][:-1] if len(line) > 1 else b"") == BUTTON: return False
        self.speakers.append(line[0]); return True

    def question(self, lines, room, head, rows):
        """The question over its answers, and the line of the first: where the scripts have it if the question fits there or can be cut
        after a sentence; else further down, or, if it is too long for that too, on a page of their own behind the whole question."""
        parts = self.fit(lines, room, head or LINES)
        if all(p[-1][-1][-1] in ENDS for p in parts[:-1]): return parts, head
        for lower in range(max(head, 1), LINES - rows + 1):
            tried = self.fit(lines, room + 1, lower)                    # the last dot is a letter's own gap
            if len(tried) == 1: return tried, lower
        return self.fit(lines, room, LINES), 0

    def convert(self, text, old, answers_at, words, placed_pages=(), placed_rows=()):
        pages, out, self.item = self.parse(text, old), [], SNES_ITEM
        spots, self.item = spots_of(old, words, self.dots), ITEM_DOTS
        for n in placed_pages: pages[n]["placed"] = True
        self.speakers, self.answers_moved, speaks = [], None, False
        for number, page in enumerate(pages):
            free = not page["centre"] and not page["placed"]
            if page["lines"] and free: speaks = self.speaks(page["lines"][0]) or speaks
            room = RIGHT - (INDENT if speaks and free else LEFT)
            answers = [page["answers"][n] for n in sorted(page["answers"])]
            if bool(answers) != bool(answers_at and number == len(pages) - 1): raise Cannot("a choice where the scripts have none, or none where they do")
            last_page = number == len(pages) - 1
            spot = spots[-1] if last_page else spots[min(number, max(0, len(spots) - 2))]
            marks = [line for n, line in placed_rows if n % len(pages) == number]
            if page["centre"]:
                parts = [self.in_the_middle(page["lines"], spot)]
            elif page["placed"]:
                parts = [self.placed(page["lines"], spot)]
            elif marks:
                x, n = next(row for row in spot[1] if row[0] not in (0, INDENT - LEFT))      # the row that the SNES has further in
                around = lambda row: ("alone", moved(row, x + (n - self.long(row)) / 2))
                if marks == [0]:
                    parts = self.fit(page["lines"], room, LINES)
                    parts[0][0] = around(parts[0][0])
                else:                                                                        # a name below a letter
                    parts = self.fit(page["lines"][:-1], room, LINES - 1)
                    parts[-1].append(around(page["lines"][-1]))
            elif answers:
                head, last = answers_at
                if len(answers) != last - head + 1: raise Cannot("another number of answers than the scripts have")
                parts, at = self.question(page["lines"], room, head, sum(len([r for r in a if r]) for a in answers)) if page["lines"] else ([[]], head)
                if at != head: self.answers_moved = head, last = at, last - head + at
                if head == 0 and page["lines"]: parts.append([])
                rows = [[[SPACE] * 6 + a[0][0]] + a[0][1:] for a in answers]
                rows += [[[SPACE] * 12 + r[0]] + r[1:] for r in answers[-1][1:] if r]           # more about the last one, below it
                if any(self.long(r) > RIGHT - LEFT for r in rows) or any(len(a) > 1 and a[1] for a in answers[:-1]) or head + len(rows) > LINES: raise Cannot("an answer is too long")
                parts[-1] = [[]] * (head - len(parts[-1])) + parts[-1] + [("answer", r) for r in rows]
            else: parts = self.fit(page["lines"], room, LINES) if page["lines"] else [[]]
            for i, rows in enumerate(parts):
                end = page["end"] if i == len(parts) - 1 else "AUTO_PAGE" if page["wait"] else "PAGE"
                out.append((rows, end, page["wait"], speaks and free))
        return self.write(out)

    def write(self, pages):
        b = bytearray()
        for n, (rows, end, wait, indent) in enumerate(pages):
            for i, row in enumerate(rows):
                answer = isinstance(row, tuple); row = row[1] if answer else row
                if i: b.append(6 if indent and not answer and not self.begins(row) else 5)
                for j, w in enumerate(row): b += bytes(([SPACE] if j else []) + w)
            last = n == len(pages) - 1
            if wait is not None: b += bytes([3, wait])
            if end == "AUTO_END": b += b"\3\0"
            elif not last: b.append((9 if end == "AUTO_PAGE" else 11) + (pages[n + 1][3] and not self.begins((pages[n + 1][0] or [[]])[0])))
        return bytes(b) + b"\0"

    def begins(self, row): return not isinstance(row, tuple) and bool(row) and any(row[0] is w for w in self.speakers)


def moved(row, dots): return [[SPACE] * max(0, round(dots / 4)) + row[0]] + row[1:]


def fixed(key, text, fixes):
    for pattern, new in fixes:
        text, found = re.subn(pattern, new, text)
        if not found: raise SystemExit(f"{key}: {pattern} is not in the official line; is this another version of the game?")
    return text


def official_texts(ds):
    """The DS version's dialogue, list by list, with the letters of the buttons for their pictures."""
    return [[re.sub("<BTN_[A-Z]+>", lambda m: DS_BUTTONS.get(m[0], m[0]), x) for x in ds.lines(f)] for f in FILES]


def tests_of(script, objects, length=length, JUMP_AT=JUMP_AT):
    """{where a script tests an answer: {where the questions are whose answer it can be, None for another value}}.

    The game keeps an answer as the line it stands on, with the object that asked (EventStartAsking), and the command TEST
    compares it with a line. So a question's answers and its tests have to move together."""
    found = {}
    for thing in range(objects):
        head = thing * FUNCTIONS * 2
        starts = {struct.unpack_from("<H", script, at)[0] for at in range(head, min(head + FUNCTIONS * 2, len(script) & ~1), 2)}
        kept, before = set(), None                          # what any function of the object can leave for the others
        while kept != before:
            before, seen, ways = set(kept), {}, [(at, frozenset(kept)) for at in starts]
            while ways:
                at, answers = ways.pop()
                while at < len(script) and (at not in seen or not answers <= seen[at]):
                    answers = seen[at] = seen.get(at, frozenset()) | answers
                    command = script[at]
                    if command == FORWARD: at += 1 + script[at + 1]; continue
                    if command == BACK: at += 1 - script[at + 1]; continue
                    if command == TEST: found.setdefault(at, set()).update(answers)
                    elif command in CHOICE_COMMANDS: answers = frozenset([at])
                    elif command in OTHER_RESULTS: answers = frozenset([None])
                    kept |= answers
                    if command in JUMP_AT:
                        jump = at + JUMP_AT[command]
                        ways.append((jump + script[jump], answers))
                    at += length(script, at)
    return found


def move_answers(game, moved_answers):
    """Tells the event scripts on which lines the answers stand now: the questions, and the tests behind them."""
    scripts, left = game.blocks("place_scripts"), set(moved_answers)
    for n, b in enumerate(scripts):
        if not b: continue
        s, at = bytearray(b), 1
        commands = commands_of(b[1:], b[0])
        lists = {s[at + a + 1] for a in commands if s[at + a] == SET_TEXT}
        moves = {}
        for a in commands:
            if s[at + a] in CHOICE_COMMANDS and len(lists) == 1:
                key = f"{min(lists)}:{s[at + a + 1]}"
                if key in moved_answers:
                    head, last = moved_answers[key]
                    moves[a] = head - (s[at + a + 2] >> 2 & 3)
                    s[at + a + 2] = s[at + a + 2] & 0xF0 | head << 2 | last; left.discard(key)
        if not moves: continue
        for a, questions in tests_of(b[1:], b[0]).items():
            by = {moves.get(q, 0) for q in questions}
            if len(by) > 1: raise SystemExit(f"script {n}: the test at {a} is for questions that moved differently")
            s[at + a + 1] += by.pop() if by else 0
        scripts[n] = bytes(s)
    if left: raise SystemExit(f"no script asks {left}")
    game.change_blocks("place_scripts", scripts)


def check_answers(original, game):
    """Every question still leads where it did: the first answer to what the first led to, and so on. Returns how many questions and
    tests there are; stops at the first that is wrong."""
    questions = tests = 0
    for n, (a, b) in enumerate(zip(original.blocks("place_scripts"), game.blocks("place_scripts"))):
        if len(a) != len(b): raise SystemExit(f"script {n} has another length")
        if not a: continue
        a, b, objects = a[1:], b[1:], a[0]
        commands, wanted, now = commands_of(a, objects), tests_of(a, objects), tests_of(b, objects)
        if commands != commands_of(b, objects) or wanted != now: raise SystemExit(f"script {n} goes other ways")
        may_differ = {k + 2 for k in commands if a[k] in CHOICE_COMMANDS} | {k + 1 for k in wanted}
        if any(x != y and k not in may_differ for k, (x, y) in enumerate(zip(a, b))): raise SystemExit(f"script {n}: something else has changed")
        lines = lambda s, q: (s[q + 2] >> 2 & 3, s[q + 2] & 3)
        for q in commands:
            if a[q] in CHOICE_COMMANDS:
                questions += 1
                (head, last), (head_now, last_now) = lines(a, q), lines(b, q)
                if last - head != last_now - head_now: raise SystemExit(f"script {n}: the question at {q} has another number of answers")
        for t, asked in wanted.items():
            tests += 1
            for q in asked:
                before, after = (a[t + 1], b[t + 1]) if q is None else (a[t + 1] - lines(a, q)[0], b[t + 1] - lines(b, q)[0])
                if before != after: raise SystemExit(f"script {n}: the test at {t} looks for answer {before + 1} of the question at {q}, and now finds answer {after + 1}")
    return questions, tests


def add_dash(game):
    glyphs, widths = bytearray(game.data("text_glyphs")), bytearray(game.data("text_glyph_widths"))
    if any(glyphs[DASH*144:DASH*144+144]) or widths[DASH]: raise SystemExit("the place for the dash is taken in this game.dat")
    glyphs[DASH*144 + 4*12:DASH*144 + 6*12] = bytes([3]*10 + [1, 0] + [1]*10 + [2, 0]); widths[DASH] = 12
    game.change("text_glyphs", glyphs); game.change("text_glyph_widths", widths)


# The DS version's items lie by category, with free slots behind each: how many slots, the SNES number of the first, how many the SNES has. The first
# slot is the empty one; key items have none in the SNES game, so theirs is the last of the numbers before.
ITEMS = [(111, 0x00, 90), (50, 0x5A, 33), (39, 0x7B, 25), (59, 0x94, 40), (43, 0xBC, 20), (45, 0xCF, 25)]


def items_of(ds, file):
    """One of the DS version's lists of items, by the SNES numbers."""
    official = ds.lines(file)
    names, at = {}, 0
    for slots, first, count in ITEMS:
        for n in range(1, count):
            names[first + n] = official[at + n]
        at += slots
    return [names.get(n, "") for n in range(242)]


def add_names(game, ds):
    """Names of any length, which the fork draws in the dialogue's letters where it finds them; the original port leaves them alone."""
    code = lambda c: SPACE if c == " " else CODES[c]
    names_of = lambda file, count: [x.replace("★", "").strip() for x in ds.lines(file)[:count]]
    for section, names in (("item_full_names", items_of(ds, "item")), ("technique_full_names", names_of("tech", 117)), ("enemy_full_names", names_of("monster", 251))):
        game.add_blocks(section, [bytes(map(code, n)) + b"\0" for n in names])


def main():
    narrow = sys.argv[-1] != "--snes-width"
    if not narrow: sys.argv.pop()
    opening = sys.argv[-1] == "--opening"
    if len(sys.argv) != 4 + opening: sys.exit(__doc__)
    dump, original, target = sys.argv[1:4]
    dry = target == "--check-all"
    if not dry and Path(target).exists() and Path(target).samefile(original): sys.exit("the new file would replace the original")
    layout = json.loads(Path(__file__).with_name("layout.json").read_text())
    ds, game = DsTexts(dump), GameDat(original)
    texts = official_texts(ds)
    conv = Converter(game, 0)
    wide = sorted(conv.long([[CODES[c] for c in w if c in CODES] for w in re.sub("<[^>]*>", "", line).split()])
                  for t in texts for x in t for line in x.split("\\") if x)
    conv.official_dots = wide[int(len(wide) * .985)]
    lists = [game.blocks(f"dialogue_texts_{n:02d}") for n in range(26)]
    wanted = [(l, n) for l in range(26) for n in range(len(lists[l]))] if not opening else [tuple(x) for x in layout["opening"]]
    done, problems, words, moved_answers = 0, [], game.blocks("text_common_words"), {}
    for l, n in wanted:
        if not texts[l][n]: problems.append((FILES[l], n, "blank in the DS version")); continue
        key = f"{l}:{n}"
        text = fixed(key, texts[l][n], FIXES.get(key, ()))
        try: lists[l][n] = conv.convert(text, lists[l][n], layout["choices"].get(key) or CHOICES.get(key), words,
                                          PLACED_PAGES.get(key, ()), PLACED_ROWS.get(key, ())).ljust(TOUCH_BYTES.get(key, 0), b"\0"); done += 1
        except Cannot as e: problems.append((FILES[l], n, str(e)))
        else:
                if conv.answers_moved: moved_answers[key] = conv.answers_moved
    print(f"{done} of {len(wanted)} lines converted; the official line is about {conv.official_dots} dots")
    for x in problems: print("  kept the SNES line:", *x)
    print("  answers moved:", *(f"{k} to line {a + 1}" for k, (a, _) in moved_answers.items()))
    if dry: return
    move_answers(game, moved_answers)
    print("  %d questions and %d tests of their answers: all as they were" % check_answers(GameDat(original), game))
    for l in {l for l, _ in wanted}: game.change_blocks(f"dialogue_texts_{l:02d}", lists[l])
    add_dash(game)
    add_end_picture(game, ds)
    if not opening:
        add_names(game, ds)
        add_light_badge(game)
        if narrow: add_narrow_letters(game, CODES)
        for x in add_texts(game, ds, CODES, items_of): print("  too long, kept the SNES words:", *x)
    Path(target).write_bytes(game.to_bytes()); print("written:", target)


if __name__ == "__main__": main()
