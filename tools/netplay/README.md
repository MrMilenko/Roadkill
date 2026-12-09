# tools/netplay: three instances on one machine under a simulated internet

`run.sh` starts a host and two joiners of `build/roadkill`, each with its own settings file,
registry and log under the output folder, and drives them with scripted keys from the title
through Multi Player, hosting / joining, the lobby (Ready, Play Game), the car select and into
the match. Every instance holds its outgoing datagrams for `[debug] net_lag_ms` +- a random
`net_jitter_ms` and drops `net_loss` percent of them (src/host/net/net_session.c), so the game's
barriers and car picks meet internet round trips. `check.sh` then merges the three logs by time
and says who left the car select with which car and who is still waiting at a barrier.

Nothing leaves the machine: no announce server (`[net] announce =`), no LAN broadcast
(`[net] lan = 0`), sessions not public, the joiners ask `127.0.0.1` directly. Ports 27450 and up.

## Run

    cmake -S . -B build -G Ninja && ninja -C build
    TM2_DATA=/path/to/disc/files tools/netplay/run.sh /tmp/netplay

It takes about two and a half minutes (three windows open). The exit status is 1 when a car
ended up with two players. Rerun `tools/netplay/check.sh /tmp/netplay` on the logs any time.

| Variable | Default | |
|---|---|---|
| `SCENARIO` | `same` | `same`: both joiners pick the car the wheel opens on at the same moment, the host the next one; 4 s later each joiner moves two cars left and picks again (only the one told "car is already selected" is still on the wheel). `distinct`: three different cars |
| `LAG`, `JITTER`, `LOSS` | 100, 30, 5 | ms, ms, percent, on every instance's outgoing datagrams (a round trip of 2 x `LAG`) |
| `HOST_CARS` | 0 | `[gameplay] net_host_cars` on every instance (docs/QOL.md 9: only the host answers car asks) |
| `SPLIT` | 0 | 1: the joiners cannot reach each other, both reach the host (`[debug] net_block_port` on each: two NATs that do not punch, which the provider does not relay) |
| `SHOTS` | 0 | a screenshot every n frames into `<out>/<instance>/shots` |
| `RUN_SECS` | 150 | how long the instances run |
| `PORT` | 27450 | the host's UDP port; the joiners take +10 and +20 |
| `JOIN_DELAY` | 8 | seconds between starting the instances |
| `J1_SHIFT`, `J2_SHIFT`, `PLAY`, `PICK` | | key timing (keys.sh) |
| `TM2_DATA`, `ROADKILL` | | the game's files (default: `disc/files` of the main checkout), the binary |

Examples:

    tools/netplay/run.sh /tmp/np                      # the car pick race, original logic
    HOST_CARS=1 tools/netplay/run.sh /tmp/np          # the same with net_host_cars
    SCENARIO=distinct LAG=150 JITTER=50 LOSS=10 tools/netplay/run.sh /tmp/np

## What the output says

    == car select and barriers (time from the host's start)
      95.057 j1 key Return down
      95.108 j1 Send: 18f20201 to 00000000 kind 04 (7 0)      <- j1 asks for car 7
      95.192 j2 Receive: from 18f20201 to 18f20301 kind 04 (7 0)
      95.192 j2 Send: 18f20301 to 18f20201 kind 06 (7 0)      <- j2 grants it to j1 ...
    ...
    == the end
    host  barrier acks sent in its last 10 s: 0, peers lost: 0
          peer 2: rtt 208 ms, ... unreliable 1091 out / 1037 in, ...   <- the match is running
    == cars
    host 1a330101 took car 8
    j1 1a330201 took car 7
    j2 1a330301 took car 7
    DESYNC: car(s) 7 taken by more than one player

Message kinds are docs/NETWORK.md section 3 (the words in brackets are +0x10 and +0x14 of the
message: the car and its holder, the barrier number, ...). A machine still sending kind 0 at the
end is waiting at a barrier; "unreliable ... in" growing is the match's car state packets.

## Caveats

- The keys are timed in frames (about 60 a second), not by what is on screen. A machine much
  slower than expected (or another program taking the CPU) can put a press on the wrong screen;
  `SHOTS=300` shows where each instance was. The windows need not be in front
  (`[debug] keep_active = 1`) and real pads are off (`[input] controller = 0`).
- The two picks are "at the same moment" only to within a few frames; the logs show how far apart
  they were. The race needs them within about a round trip.
- Screenshots and logs show the game's data: keep the output folder out of the repository.
