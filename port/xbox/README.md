# Roadkill on the original Xbox

`make -C port/xbox -j8` builds `build/xbox/default.xbe` on macOS or Linux with
[OXDK](https://github.com/MrMilenko/OXDK) (clang, lld-link, cxbe) and its SDL2x port. You need
OXDK in `~/OXDK` (or `OXDK_DIR`) with your own XDK's libraries and headers in OXDK's `xbox/xdk`, as
OXDK's instructions say; none of it is in this repository.

The game is Roadkill's own `src/`, unchanged but for a few `ROADKILL_XBOX` / `ROADKILL_NO_TLS`
switches. This folder adds what the desktop gets from its C library and OS:

| File | |
|---|---|
| `compat/` | the C99 / POSIX headers the XDK's Visual C++ 2003 library lacks (`rk_xbox.h` is included first in every file) |
| `xbox_os.c` | `host/os/os.h`: the 64 MB game space reserved and committed as the game touches it; per-thread blocks in place of `__thread` |
| `xbox_posix.c`, `xbox_pthread.c`, `xbox_libm.c` | snprintf, the environment, `/` paths, directories, clocks; threads, mutexes, condition variables; C99 math |
| `xbox_main.c` | the entry point, `D:\roadkill.log`, the crash report with its call chain, the pad as arrow keys / Enter / Esc in the menus and the left stick's special move taps |
| `xbox_screen.c` | the 640 x 480 video mode (480p), the picture scaled into it, the mouse cursor |
| `xbox_net.c` | `host/net/net_sock.h` on XNet: UDP with security bypassed (play with PCs), DNS, the console's address; a socket's sends go out from its receiving thread (XNet loses a `sendto` while another thread waits in `select`) |

Install: the XBE in a folder on the hard disk with `data\` beside it holding everything from the
Twisted Metal 2 PC CD, and for the music `data\music\` from `scripts/convert_music.py` (or the CD
image's `.cue` / `.bin`, ten times the size). Settings and the log go
next to the XBE.

Status: a test build, released with the desktop builds (`Roadkill-<version>-xbox-test.zip` on
the releases page; it is built by hand, since CI has no XDK). Single player and network play with
the desktop builds work; the game draws through Roadkill's DirectDraw host into an SDL texture
that SDL2x presents with Direct3D 8 (a native Direct3D 8 path is the next step). Floats are
computed in SSE as on the desktop (the Makefile), so every platform plays the same game.
