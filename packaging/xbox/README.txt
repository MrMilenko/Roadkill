ROADKILL for the original Xbox: test build
==========================================

Twisted Metal 2 (the 1997 PC version), native on the original Xbox, built
from the TM2-Win9x Decomp. Plays online with Roadkill on Windows, macOS and
Linux. https://github.com/MrMilenko/Roadkill/releases

You need a console that runs your own code (softmodded, modded or a
development kit) and your own Twisted Metal 2 PC CD. No game files or SDK
files are included.

INSTALL
  1. Fill data\ from your CD (see data\PUT_YOUR_GAME_FILES_HERE.txt).
  2. Edit roadkill.ini: your [player] name / alias for network play.
  3. FTP the Roadkill folder to the console, e.g. E:\Games\Roadkill\, and
     launch default.xbe.

UPDATING
  Replace default.xbe (and README.txt) only. Keep your data\ folder and
  your roadkill.ini. Everyone in a network game needs the same version,
  on the Xbox and on the PC: a game from another version isn't listed.

CONTROLS
  Menus:    d-pad = arrow keys, A or START = Enter, B or BACK = Esc
  Driving:  left stick steer, right / left trigger gas / brake,
            A machine guns, X fire weapon, B turbo, Y tight turn,
            White / Black previous / next weapon,
            d-pad up / down radar / enemy list, left / right VR mode
  Special moves (freeze, mines, jump, ...): quick flicks of the left stick,
            the same sequences the PC game takes on the arrow keys
  START in a match: the game's Mid-Game Options (view and detail
            settings, quit to the title screen)
  (an older install keeps its 1997 layout: Options > Input Config >
  JOYSTICK DEFAULT once)

NETWORK PLAY
  Multi Player > Internet TCP/IP > Join (or New Game to host). Games are
  found on your home network and on roadkill.horrible.dev. The Xbox has
  no keyboard for the name fields: your names come from roadkill.ini
  ([player] name / alias, [net] session_name).

EXTRAS
  In roadkill.ini under [gameplay]: unlock_hidden_cars (Minion, Sweet
  Tooth), play_dark_tooth (Dark Tooth), hidden_arenas (Suicide Swamp,
  Cyburbia, Roof Tops in network games), net_host_cars (network car picks
  decided by the host: no two players with one car). Set to 1 to turn on.

PROBLEMS
  roadkill.log beside default.xbe: the version, what happened, the
  network, and a crash report if it crashes. Grab it over FTP once you're
  back at the dashboard (while Roadkill runs the game owns the network, so
  FTP doesn't answer) and include it with your report. It is written anew
  each time Roadkill starts, so fetch it before you launch again.

Runs on a stock 64 MB console (about 32 MB in a match) and on 128 MB.

LICENSE
  Roadkill is GPL-3.0-or-later (LICENSE.txt); the source and how to build
  this yourself: https://github.com/MrMilenko/Roadkill (port/xbox).
  Includes SDL2x (zlib), FFmpeg's Indeo decoders (LGPL-2.1-or-later) and
  dr_mp3 / dr_flac (public domain): THIRD_PARTY.txt.
  Twisted Metal is a trademark of Sony Interactive Entertainment. Roadkill is
  not affiliated with or endorsed by Sony.
