# Official script (DS version) for the port

Tools that put the English text of the player's own dump of the DS version (USA, En/Fr) into the port's `game.dat`. Nothing of the games is in here, and nothing of them
may be committed: no ROM, no DS dump, no extracted text or tables, no `game.dat`, no screenshots.

    python -I tools/patch_script.py <DS dump> <original game.dat> <new game.dat>
    python -I tools/show_patch.py   <original game.dat> <new game.dat>                     layout check
    python -I tools/verify_patch.py <DS dump> <original game.dat> <new game.dat>     word-for-word check

`dsmsg.py` reads the texts out of the dump. The DS version has the SNES game's buttons, so its lines about them are used as they are.

`make_layout.py` writes `layout.json` from the event scripts. `hand_fixes.py` holds the few changes to single lines.
[NAMES.md](NAMES.md) is the survey for full item, technique and enemy names.

## Names

`patch_script.py` also adds the sections `item_full_names`, `technique_full_names` and `enemy_full_names`: the official names at any length.
`world/names.c` finds and measures them; `menu/full_names.c` and `btlgfx/battle_names.c` draw them in the dialogue's letters. Without the
sections, and in Japanese, everything is as in the original port. `FULL_NAME_KINDS` in `menu/menu_core.h` says whether the bag's type labels
stand behind the counts. The old names of 10 letters stay in `item_names`, for the pictures and for names that do not fit.

## Narrow letters

`tools/narrow_letters.py`, run by `patch_script.py`, adds the menus' letters at their own widths: the sections `narrow_letters` and
`narrow_letter_widths`. Most are the SNES menu letters as they are, read from the player's `game.dat`; the rest are drawn in the tool.
With `--snes-width` as last argument they are left out, and the names are in the dialogue's letters.

- With them the names are in these letters, and the windows end where the SNES's do. Equipment and shop have their middle frame moved.
- On the equipment screen every window has its whole frame. The left ones are a column wider than the SNES's; list names have 94 dots there, so two
  lose a dot or three at the blank and the apostrophe. The hand and what is worn stand 3 dots further right, clear of the longest names.
- In the shop "Buy" stands where the SNES has it and "Sell" as far behind it as there (`ShopNamesRoom`, `aside`); their hand and triangle follow.
- `menu/narrow_text.c` sets the menus' other words and numbers when a row goes to the picture; the pages stay as the texts write them.
- Limits, with the shadow's dot: items 97 dots, enemies 104, techniques 98. The longest names are at the limit.
- The battle keeps the SNES's own digits everywhere, 7 dots from one to the next instead of 8: the party's points (`battle_party.c`) and what is
  beside the lists of items and techniques (`battle_closer.c`). The word behind an item is in narrow letters.
- On the equipment screen "SPD.", "EV." and "STAM." stand 3 dots further left, so that "STAM." is as far before two digits as on the SNES.
- Where games are saved and loaded "LV" stands over "MP" (`level_apart`).
- Still in the SNES's wide letters: the battle commands.

## Where the text stands

Pages that the DS version marks as centred, and chest messages, go in the middle of the window as there, from the SNES text's row on. Each such line begins
with the code 16, which the cartridge's texts do not use: the program (`centred_start` in `world/text_codes.c`) then measures the line with the names and
numbers it has at that moment, so that short and long names stand in the middle alike.

Chapters and eras go around the middle of the SNES words (`snes_rows.py`). Titles and signatures that the DS version has as plain text, but the SNES sets
in, are listed in `hand_fixes.py` (`PLACED_PAGES`, `PLACED_ROWS`) and go where the SNES has them, in blanks of 4 dots.
A page on which somebody begins to speak starts at the left, with the lines below set in, as on the SNES. Where a question would be cut
in the middle of a sentence, its answers stand lower, or on a page behind it (`Converter.question`). The scripts know an answer by its line, so `move_answers` moves
the question and every test of its answer. `check_answers` then follows all the ways through both sets of scripts and stops the build if any
answer leads elsewhere than in the SNES version.

## Other texts

`tools/light_badge.py`, run by `patch_script.py`, redraws the equipment screen's "Lightning" as "Light", the official name of that kind of magic. No release
has this badge: the letters are drawn by hand after the SNES ones, on the player's own background.

`tools/other_texts.py`, run by `patch_script.py`, puts in the DS version's words for places, explanations of items and techniques, the enemies' lines, battle
messages, chests, chapters, eras, settings and the menus' small labels. Notes:

- The font has a new gap (0xF5: 2 dots) for lines a little too long. What needs still less has two lines in the battle band, or the DS version's short form in the bag.
- Rooms: 211 dots in the menus (the longest SNES explanation), 240 in the battle band, 128 for a place. Place names over 96 dots have tiles of
  their own (`LONG_NAME_TILES` in `world/world_map.h`). The technique screen shows long explanations on two lines (`MenuTechTwoLines`).
- Six item explanations are too long for the bag's one line and have the DS version's short form from its equipment list. The Race Recorder keeps the SNES words:
  the DS ones are too long and have no short form.
- The element pictures at the end of some technique explanations have no SNES letter and are left out.
- 9:119 has "with the Y Button" where the DS version sends the player to the main menu: the SNES game's menu cannot change the party.
- STR. and ACC. are our own short forms, as no version has any (looked through: the DS version's texts and menu pictures).
- 14 enemy lines and 3 explanations of techniques are too long for the battle band's line; it has a second one for them (`band_tall`).
- The battle commands stay as on the SNES (Att., Comb, in its letters): the full words run into the hand of the next window.
- The bad ending has the DS version's words in the SNES scene's letters, with a comma made for it (`bad_ending`).
- The Escape screen has the narrow letters, and its quick save the same chapter and era names as the save screen.
- Still SNES because the official words are too wide: "Erase old save?", "Can't do that!". Because the DS version has no real match: Stereo,
  Save Skill/Item Cursor?, Battle Gauge Speed, "Who'll you replace?". Left as they were though it has something like them: the buttons' names
  in the control settings, Standard, Use/Move, and the short stat names.
- Not looked at: the touch controls' texts and the credits.
