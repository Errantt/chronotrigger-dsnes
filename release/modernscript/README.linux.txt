Chrono Trigger: Modern Script @VERSION@, for Batocera and other 64-bit Linux

An unofficial fan project. It is not made, supported or endorsed by Square Enix, nor by the author of the project it is made
from, https://github.com/jeff-strutb/chronotrigger. Please report problems here and not there:
https://github.com/Errantt/chronotrigger-modernscript

It has no game data in it. The first start makes the data from your own copies of the game:

  Chrono Trigger (USA), Super Nintendo           .sfc or .smc   MD5 a2bc447961e52fd2227baed164f729dc
  Chrono Trigger (Japan), Super Famicom          .sfc or .smc   MD5 9d56fb54af198d43dcd62550767999df
  Chrono Trigger (USA) (En,Fr), Nintendo DS      .nds           MD5 cb379392a800e236f80b55c84f123e99
  Final Fantasy Chronicles (USA, Rev 1), the Chrono Trigger disc, only for the movies
                                                 .bin           MD5 ea9a248a933657f72641eccb5b372413

ON BATOCERA
  1. Copy the folder ChronoTriggerModernScript into the "ports" folder of your ROMs.
  2. Copy your files into it, beside "chronotrigger", not zipped. Their names do not matter.
  3. Update the game lists and start "Chrono Trigger Modern Script" from Ports. The first start takes a little longer.
  4. Once it plays, you can take your files out of the folder again.
  If it goes back to the menu, "How to set up.txt" in the folder says which file is missing or not the right one, and
  chronotrigger-log.txt has the rest. It needs a graphics card with Vulkan.
  Your saves are in /userdata/saves/ports/chrono-trigger-modernscript, and the game's data in "data" in this folder.

ON ANOTHER LINUX
  Put your files beside "chronotrigger" and start it. Saves are then in "saves" in this folder. If the folder cannot be
  written, saves and data are in ~/.local/share/chrono-trigger-modernscript.

SAVES
  Beside each game1.sav there is a game1.bak: the game as it was when you last started the program. If a save turns out damaged,
  that copy is used by itself. A save this version cannot read shows as "Empty". Saving there keeps the old file as
  game1-kept1.sav. "Can't save!" means nothing was written (a full disk, for example), and your old save is as it was.
  It keeps its saves apart from the original project's. The quick save of the pause screen works only in the version that made
  it, so save in the game itself before an update.

SOURCE CODE
  This program   https://github.com/Errantt/chronotrigger-modernscript   commit @FORK@
  Its engine     https://github.com/jeff-strutb/nativeshvc   commit @ENGINE@
  The engine is under the GNU Affero General Public License 3. The licences are in the folder "licences".
