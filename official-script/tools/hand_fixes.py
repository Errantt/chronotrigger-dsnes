"""Changes to single lines before they are converted: the one that the SNES game cannot do, and breaks where a line would not fit. A fix is
list:line -> [(pattern, replacement)]; only the fragments that change are here."""
DS_BUTTONS = {"<BTN_CONF>": "A", "<BTN_WARP>": "Y"}         # the DS version has pictures of them
FIXES = {
    "4:33": [("forbidden.", "forbidden.<PAGE><CT>")],
    "9:119": [(r"via (\w+ ){2}\w+", "with the Y Button")],               # the SNES game's menu cannot do it
    "15:213": [("My great-great-great-", "My great-great-great- ")],
    "20:199": [("blows. ", "blows.<PAGE><CT>")],
    "21:76": [("see!", "see!<PAGE>"), (r"[ \u3000]{2,}", r"\\")],        # the two columns are too wide
}
CHOICES = {"12:62": [2, 3], "14:173": [2, 3]}       # answers in the text that make_layout.py finds no script for: as the SNES text has them
# Pages that the DS version marks as centred go where the SNES has them (Converter.placed). These the SNES places too, but the DS version has them as
# plain text: whole pages (their numbers), and single rows (page, line of the DS version's), a title or the name below a letter.
PLACED_PAGES = {"16:145": [-1], "17:17": [-1], "20:0": [0], "20:186": [0]}
PLACED_ROWS = {"4:25": [(-1, -1)], "15:44": [(0, 0), (-1, -1)], "15:108": [(-1, -1)], "21:44": [(-1, -1)], "22:13": [(-1, -1)]}
# The port puts other words into these English lines for touch screens, by byte position (touch_texts.c). It does so at every start, so a
# line must stay as long as the last byte it names. With the official text the touch wording itself is wrong until that table is redone.
TOUCH_BYTES = {"1:94": 33, "1:166": 32, "2:3": 58, "2:4": 113, "2:36": 191, "2:40": 197, "2:41": 180, "3:61": 45, "3:63": 41, "6:94": 18,
               "6:115": 37, "7:14": 108, "7:108": 88, "7:109": 76, "9:119": 62, "9:121": 149, "20:25": 70, "20:31": 48}

# Signs, notices and gravestones, which go around the middle of the window, as the DS version has them.
SIGNS = "2:1 2:51 3:87 3:88 3:89 3:90 4:33 17:7 17:8 17:94 20:199".split()
