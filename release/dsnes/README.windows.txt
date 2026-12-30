@NAME@ @VERSION@

An experimental release of an unofficial fan project, based on version 1.3 of https://github.com/jeff-strutb/chronotrigger.
It is not made, supported or endorsed by Square Enix, nor by the author of that project. Please report problems here and not
there: https://github.com/Errantt/chronotrigger-dsnes

It has no game data in it. The first start makes the data from your own copies of the game:

  Chrono Trigger (USA), Super Nintendo           .sfc or .smc   MD5 a2bc447961e52fd2227baed164f729dc
  Chrono Trigger (USA) (En,Fr), Nintendo DS      .nds           MD5 cb379392a800e236f80b55c84f123e99
  Final Fantasy Chronicles (USA, Rev 1), the Chrono Trigger disc, only for the movies
                                                 .bin           MD5 ea9a248a933657f72641eccb5b372413

HOW TO START
  Unpack the whole folder to a place of your own, such as a Games folder, and open chronotrigger.exe. It asks for your files
  the first time. After that they are not needed for playing, but keep a copy: a later version may ask for one again.
  If you have set up 0.1.1 or before, it asks for the DS ROM once more, and only for that.
  The program is not signed, so Windows may warn you about it the first time.

SAVES
  Your saved games are in "saves" in this folder, and the game's data is in "data". Deleting this folder deletes both, so keep
  a copy of "saves". If this folder cannot be written, both are kept in %APPDATA%\chrono-trigger-dsnes instead.
  Beside each game1.sav there is a game1.bak: the game as it was when you last started the program. If a save turns out damaged,
  that copy is used by itself. A save this version cannot read shows as "Empty". Saving there keeps the old file as
  game1-kept1.sav. "Can't save!" means nothing was written (a full disk, for example), and your old save is as it was.
  A new game asks if you want the DS version's extra content. A save that has it cannot be read by version 0.1.1 or before.
  It keeps its saves apart from the original project's. To go on with a save from there, copy what is in its "saves" folder
  into this one.

UPDATES
  Unpack the new version over the folder of the old one. Or unpack it somewhere else and start it once before you delete the
  old folder: it copies your saves and the data from there. Up to 0.5.0 this was called "Modern Script", and the same goes for
  those versions. The old folder is left as it was. A quick save made on the pause screen brings back the exact moment only in
  the version that made it. A newer version puts you back in the place you were in, but cannot load one made in a battle, a
  menu or a scene. So save in the game itself first.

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
