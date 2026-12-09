#!/bin/sh
# tools/netplay/run.sh: three Roadkill instances on this machine (a host and two joiners) driven
# through Multi Player -> host / join -> the lobby -> Ready -> Play Game -> car select -> the match,
# under a simulated internet ([debug] net_lag_ms / net_jitter_ms / net_loss). See README.md.
#
#   tools/netplay/run.sh [out dir]
#
# Variables (defaults in brackets):
#   TM2_DATA      the game's files [../disc/files beside the main checkout]
#   ROADKILL      the binary [build/roadkill]
#   SCENARIO      same: both joiners pick the default car at the same frame (the host another one)
#                 distinct: every player a different car [same]
#   LAG JITTER LOSS   ms, ms, percent on every instance's outgoing datagrams [100 30 5]
#   PORT          the host's UDP port; the joiners use PORT+10 and PORT+20 [27450]
#   RUN_SECS      how long the instances run before they are stopped [150]
#   SHOTS         a screenshot every n frames into <out>/<instance>/shots (0: none) [0]
#   JOIN_DELAY    seconds between starting one instance and the next [8]
#   HOST_CARS     [gameplay] net_host_cars on every instance (1: only the host answers car asks) [0]
#   SPLIT         1: the two joiners cannot reach each other (each drops what it sends to the
#                 other, [debug] net_block_port), both reach the host [0]
#
# Nothing leaves this machine: no announce server, no LAN broadcast, joiners ask 127.0.0.1.
set -u
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
out=${1:-$repo/build/netplay}
ROADKILL=${ROADKILL:-$repo/build/roadkill}
SCENARIO=${SCENARIO:-same}
LAG=${LAG:-100}
JITTER=${JITTER:-30}
LOSS=${LOSS:-5}
PORT=${PORT:-27450}
RUN_SECS=${RUN_SECS:-150}
SHOTS=${SHOTS:-0}
JOIN_DELAY=${JOIN_DELAY:-8}
HOST_CARS=${HOST_CARS:-0}
SPLIT=${SPLIT:-0}
if [ -z "${TM2_DATA:-}" ]; then
    # a worktree lives under <main checkout>/.claude/worktrees/<name>
    for d in "$repo/disc/files" "$repo/../../../disc/files"; do
        [ -d "$d" ] && TM2_DATA=$(cd "$d" && pwd) && break
    done
fi
[ -n "${TM2_DATA:-}" ] && [ -d "$TM2_DATA" ] || { echo "set TM2_DATA to the game's files" >&2; exit 2; }
[ -x "$ROADKILL" ] || { echo "no $ROADKILL (build first)" >&2; exit 2; }
export TM2_DATA

# The key scripts (frames at about 60 a second; click/X/Y is a click at game pixel X, Y).
# Shared start: 1100 Right, 1140 Return = Multi Player on the title menu.
. "$here/keys.sh"

rm -rf "$out"
mkdir -p "$out"

# one instance: its own settings file, registry and log
start() {
    name=$1 port=$2 keys=$3 join=$4 pname=$5 block=$6
    d="$out/$name"
    mkdir -p "$d"
    cat >"$d/roadkill.ini" <<EOF
[display]
scale = 1
vsync = 1
skip_movies = 1
[audio]
sound = 0
[gameplay]
net_host_cars = $HOST_CARS
[paths]
registry = $d/registry.txt
[input]
; a real pad on this machine would drive every instance at once
controller = 0
[player]
name = $pname
alias = $pname
[net]
port = $port
join = $join
lan = 0
announce =
public = 0
timeout = 10
session_name = netplay
[debug]
keep_active = 1
net_log = 1
net_lag_ms = $LAG
net_jitter_ms = $JITTER
net_loss = $LOSS
net_block_port = $block
keys = $keys
shot_every = $SHOTS
shot_dir = $d/shots
EOF
    # the setup screen's Join / New Game buttons need a provider selected
    printf 'K\tHKLM\nK\tHKLM\\Software\nK\tHKLM\\Software\\Sony Interactive\nK\tHKLM\\Software\\Sony Interactive\\Twisted Metal 2\nK\tHKLM\\Software\\Sony Interactive\\Twisted Metal 2\\1.0.1\nV\tHKLM\\Software\\Sony Interactive\\Twisted Metal 2\\1.0.1\tNetProviderName\t1\t%s\n' \
        "496e7465726e6574205443502f495020436f6e6e656374696f6e20466f7220446972656374506c617900" >"$d/registry.txt"
    # every log line stamped with the wall clock (the three logs are compared by time)
    (TM2_SETTINGS="$d/roadkill.ini" SDL_RENDER_DRIVER=software TM2_KEYS_LOG=1 \
        sh -c 'echo $$ >"$1"; exec "$2"' _ "$d/pid" "$ROADKILL" 2>&1 |
        perl -MTime::HiRes=time -ne 'BEGIN { $| = 1 } printf "%.3f %s", time, $_' >"$d/stderr.log") &
    sleep 1
    echo "started $name (pid $(cat "$d/pid"), UDP $port)"
}

stop_all() {
    for n in host j1 j2; do
        [ -f "$out/$n/pid" ] && kill "$(cat "$out/$n/pid")" 2>/dev/null
    done
}
trap 'stop_all; exit 130' INT TERM

echo "scenario $SCENARIO, net_host_cars $HOST_CARS, split $SPLIT, lag $LAG ms, jitter +-$JITTER ms, loss $LOSS %, out $out"
start host "$PORT" "$HOST_KEYS" "" Host 0
sleep $((JOIN_DELAY - 1))
start j1 $((PORT + 10)) "$J1_KEYS" "127.0.0.1:$PORT" One "$([ "$SPLIT" = 1 ] && echo $((PORT + 20)) || echo 0)"
sleep $((JOIN_DELAY - 1))
start j2 $((PORT + 20)) "$J2_KEYS" "127.0.0.1:$PORT" Two "$([ "$SPLIT" = 1 ] && echo $((PORT + 10)) || echo 0)"

end=$(($(date +%s) + RUN_SECS))
while [ "$(date +%s)" -lt "$end" ]; do
    alive=0
    for n in host j1 j2; do kill -0 "$(cat "$out/$n/pid")" 2>/dev/null && alive=1; done
    [ $alive = 1 ] || break
    sleep 2
done
stop_all
sleep 1
"$here/check.sh" "$out"
