PUT YOUR TWISTED METAL 2 FILES IN THIS FOLDER
=============================================

Roadkill does not include the game. It runs the files from your own
Twisted Metal 2 PC CD (the 1997 Windows 95 version).

Easiest, on a PC or Mac with Python 3 (and ffmpeg for the music):

    python3 import_disc.py "path/to/Twisted Metal 2.cue" data

run from this Roadkill folder. It copies the game's files out of your
.cue / .bin rip (or .iso, or the disc) into this folder and turns the CD
music into MP3s in data/music. Then FTP the whole Roadkill folder to the
console.

By hand: copy everything from the CD into this folder (TM2.EXE directly
in it). Music needs data/music from import_disc.py or convert_music.py:
the Xbox can't play the .bin image's audio efficiently.
