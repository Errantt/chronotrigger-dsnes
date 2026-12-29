"""Put the DS version's own places, and all that is in them, behind the SNES game's in a game.dat that patch_script.py has made.

  python -I add_extra.py <DS dump> <game.dat with the DS script> <new game.dat>
"""
import struct, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
sys.path.append(str(Path(__file__).resolve().parents[2] / "native/ct/tools"))
from dsmsg import DsTexts
from gamedat import GameDat
from other_texts import Texts
from patch_script import CODES
from extra import texts
from extra.ds_program import DsProgram
from extra.foes import Foes
from extra.gear import Gear
from extra.items import Items
from extra.worlds import Worlds
from extra.places import Places, OLD, PLACES


def main():
    if len(sys.argv) != 4: sys.exit(__doc__)
    dump, original, target = sys.argv[1:4]
    if Path(target).exists() and Path(target).samefile(original): sys.exit("the new file would replace the original")
    ds, game = DsTexts(dump), GameDat(original)
    program, items = DsProgram(ds), Items()
    places = Places(game, program, items)
    places.add()
    asked = places.add_scripts(texts.list_of)
    places.finish_scripts(texts.add(game, ds, asked))
    Gear(game, program, items).add(ds)
    Foes(game, program, items).add(ds)
    Worlds(game, program).add(Texts(game, ds, CODES))
    new = PLACES - OLD
    game.change("side_set_of_place", game.data("side_set_of_place", 0) + b"\xFF\xFF" * new, 0)
    game.change_blocks("place_rooms", game.blocks("place_rooms", 0) + [b""] * new, 0)
    for name in ("pause_place_eras", "menu_place_eras"): game.change(name, game.data(name, 0) + b"\xFF" * new, 0)
    for s in game.sections:
        if s[1] in ("place_records", "place_layouts", "place_colours", "place_moving_colours", "ground_sheet_sets"): print(" ", s[1], s[2], s[3])
    Path(target).write_bytes(game.to_bytes()); print("written:", target)


if __name__ == "__main__": main()
