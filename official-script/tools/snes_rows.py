"""Where the texts of the SNES game stand in their windows, read from their codes."""
SPACE, SPACE_DOTS, CODE_INDENT = 0xEF, 4, 12      # the codes 6, 8, 10 and 12 begin a row further in
SNES_ITEM, OFFICIAL_ITEM = 54, 67               # how long an item's name is on average, for the lines that name one


def spots_of(old, words, dots):
    """Where the SNES text has its rows: for each page the blank rows above, and (start in dots, width) of each row with letters."""
    codes, i = [], 0
    while i < len(old) and old[i]:
        c = old[i]; i += 1
        if c == 3 and old[i] == 0: break
        if c in (1, 2, 3, 0x12): i += 1
        elif 0x21 <= c < 0xA0: codes += words[c - 0x21]
        else: codes.append(c)
    pages, row, indent = [[]], [], 0
    def end_row():
        letters = bytes(row).strip(bytes([SPACE]))
        blanks = len(row) - len(bytes(row).lstrip(bytes([SPACE])))
        pages[-1].append((indent + SPACE_DOTS * blanks, dots(letters)) if letters else None)
    for c in codes:
        if not 5 <= c <= 12: row.append(c); continue
        end_row(); row, indent = [], 0 if c & 1 else CODE_INDENT
        if c >= 9: pages.append([])
    end_row()
    return [(next((n for n, x in enumerate(p) if x), 0), [x for x in p if x] or [(0, 0)]) for p in pages]


def middle_of(rows):
    """Halfway between the first dot and the last of all the rows."""
    return (min(x for x, _ in rows) + max(x + n for x, n in rows)) / 2
