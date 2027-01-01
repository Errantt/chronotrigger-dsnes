@NAME@ @VERSION@ for Linux

An experimental release of an unofficial fan project, based on version 1.6 of https://github.com/jeff-strutb/chronotrigger.
It is not made, supported or endorsed by Square Enix, nor by the author of that project. Please report problems here and not
there: https://github.com/Errantt/chronotrigger-dsnes

It has no game data in it. The first start makes the data from your own copies of the game:

  Chrono Trigger (USA), Super Nintendo           .sfc or .smc   MD5 a2bc447961e52fd2227baed164f729dc
  Chrono Trigger (USA) (En,Fr), Nintendo DS      .nds           MD5 cb379392a800e236f80b55c84f123e99
  Final Fantasy Chronicles (USA, Rev 1), the Chrono Trigger disc, only for the movies
                                                 .bin           MD5 ea9a248a933657f72641eccb5b372413

WHAT IT NEEDS
  A 64-bit PC (x86_64) with glibc 2.27 or later, as most systems since 2018 have, a graphics card with Vulkan, X11 or
  XWayland, and ALSA for the sound (PipeWire and PulseAudio both offer it). Nothing has to be installed for it otherwise.

HOW TO START
  1. Unpack the whole folder to a place of your own, somewhere you can write.
  2. Copy your files into it, beside "chronotrigger", not zipped. Their names do not matter.
  3. Open "chronotrigger". If your file manager does not start it, open a terminal in the folder and type  ./chronotrigger
     The first start takes a little longer, with no window until it is done.
  4. Once it plays, you can take your files out of the folder again. Keep a copy: a later version may ask for one again.
     If you have set up 0.1.1 or before, only the DS ROM is needed once more.
  If nothing opens, look for "How to set up.txt" in the folder: it says which file is missing or not the right one. If it is
  not there, start the game in a terminal, or look into log.txt in "saves".
  For Steam, choose Add a Non-Steam Game and pick "chronotrigger".
  Your saves are in "saves" in this folder, and the game's data in "data". Deleting this folder deletes both, so keep a copy of
  "saves". If the folder cannot be written, both are in ~/.local/share/chrono-trigger-dsnes instead.

ON BATOCERA (optional)
  1. Copy the folder ChronoTriggerDSNES into the "ports" folder of your ROMs.
  2. Copy your files into it, beside "chronotrigger", not zipped.
  3. Update the game lists and start "Chrono Trigger DSNES" from Ports.
  4. Once it plays, you can take your files out of the folder again. Keep a copy: a later version may ask for one again.
     If you have set up 0.1.1 or before, only the DS ROM is needed once more.
  If it goes back to the menu, "How to set up.txt" in the folder says which file is missing or not the right one, and
  chronotrigger-log.txt has the rest.
  Your saves are in /userdata/saves/ports/chrono-trigger-dsnes there, and the game's data in "data" in this folder.
  Up to 0.5.0 this was called "Modern Script". The first start copies those saves from chrono-trigger-modernscript and leaves
  them there. Take the old folder out of "ports" once this one plays: its entry goes on with the old saves.

SAVES
  To update, unpack the new version over the folder of the old one. Or unpack it somewhere else and start it once before you
  delete the old folder: it copies your saves and the data from there. That goes for "Modern Script", up to 0.5.0, too.
  Beside each game1.sav there is a game1.bak: the game as it was when you last started the program. If a save turns out damaged,
  that copy is used by itself. A save this version cannot read shows as "Empty". Saving there keeps the old file as
  game1-kept1.sav. "Can't save!" means nothing was written (a full disk, for example), and your old save is as it was.
  A new game asks if you want the DS version's extra content. A save that has it cannot be read by version 0.1.1 or before.
  It keeps its saves apart from the original project's. A quick save made on the pause screen brings back the exact
  moment only in the version that made it. A newer version puts you back in the place you were in, but cannot load one made in
  a battle, a menu or a scene. So save in the game itself before an update.

KEYS (the pause screen changes them all; a controller works as it is plugged in)
  Arrow keys  move                      Q, W         previous, next
  X           confirm, talk             Tab          the map
  Z           cancel; held, run         Return, Esc  the pause screen
  S           the menu                  F11          full screen, or a window
  A           exchange: who goes along

SOURCE CODE
  This program   https://github.com/Errantt/chronotrigger-dsnes   commit @FORK@
  Its engine     https://github.com/jeff-strutb/nativeshvc   commit @ENGINE@
  The engine is under the GNU Affero General Public License 3. The licences are in the folder "licences".
