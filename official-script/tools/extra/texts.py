"""What is said in the DS version's own places."""
from patch_script import Cannot, Converter, FILES

NEW_FILES = ["exms0", "exms1", "exms2", "exms3", "ques0"]
OLD_LISTS = len(FILES)
MORE_SAID = 9, 11                   # the End of Time's, and the one of the Epoch
# The DS version's numbers of the lists that the SNES game has too, in its own order.
OF_DS = {0: 6, 1: 7, 2: 1, 3: 24, 4: 8, 5: 25, 6: 15, 7: 16, 8: 17, 9: 2, 10: 20, 11: 21, 12: 5, 13: 4, 14: 22, 15: 3, 16: 9, 17: 10, 18: 11,
         19: 12, 20: 13, 21: 14, 22: 18, 23: 23, 24: 19, 25: 0}


def list_of(number): return OF_DS.get(number, number)


def add(game, ds, asked):
    """The new lists. Hands back the questions whose answers stand on other lines than the scripts have them."""
    conv, moved, words = Converter(game, 200), {}, game.blocks("text_common_words")
    for n, file in enumerate(NEW_FILES):
        out, bad = [], []
        for number, text in enumerate(ds.lines(file)):
            key = OLD_LISTS + n, number
            if not text: out.append(b"\0"); continue
            try: out.append(conv.convert(text, b"\x0d\x0d\x0d\x0d\0", asked.get(key), words))
            except Cannot as e: out.append(b"\0"); bad.append((number, str(e), text[:70]))
            else:
                if conv.answers_moved: moved[key] = conv.answers_moved
        for x in bad: print("  not converted:", file, *x)
        game.add_blocks(f"dialogue_texts_{OLD_LISTS + n:02d}", out, 0)
    # and what the DS version says more in the old ones
    for number in MORE_SAID:
        blocks = game.blocks(f"dialogue_texts_{number:02d}"); more = []
        for n, text in enumerate(ds.lines(FILES[number])[len(blocks):], len(blocks)):
            more.append(conv.convert(text, b"\x0d\x0d\x0d\x0d\0", asked.get((number, n)), words) if text else b"\0")
            if text and conv.answers_moved: moved[number, n] = conv.answers_moved
        for lang in game.languages(): game.change_blocks(f"dialogue_texts_{number:02d}", game.blocks(f"dialogue_texts_{number:02d}", lang)[:len(blocks)] + more, lang)
        print("  list", number, "has", len(more), "more lines")
    return moved
