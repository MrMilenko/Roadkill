#!/bin/sh
# tools/netplay/check.sh <out dir>: what a run.sh run got to, from the three stamped logs.
#
#   - the car select timeline, all three logs merged by time: key presses, car asks (kind 4),
#     grants (6), "already taken" (7), "taken by" (8), start (0x15), barrier releases (1);
#   - who is still waiting at a barrier at the end (kind 0 acks sent in the last 10 s);
#   - the match: car state packets (type 22) seen.
out=${1:?out dir}
names="host j1 j2"

echo "== car select and barriers (time from the host's start)"
t0=$(head -1 "$out/host/stderr.log" | cut -d' ' -f1)
for n in $names; do
    sed "s/^\([0-9.]*\) /\1 $n /" "$out/$n/stderr.log"
done | sort -n -k1,1 -s |
    grep -E 'key (Return|Left|Right) down|click .* down|kind (01|04|06|07|08|15)|simulating|joined "|hosting' |
    awk -v t0="$t0" '{ $1 = sprintf("%8.3f", $1 - t0); print }' |
    sed -e 's/roadkill net: //' -e 's/, 32 bytes, type 11//' -e 's/tm2 host: //'

echo
echo "== the end"
for n in $names; do
    f="$out/$n/stderr.log"
    last=$(tail -1 "$f" | cut -d' ' -f1)
    acks=$(awk -v l="$last" '$1 > l - 10 && /Send: .* kind 00/' "$f" | wc -l | tr -d ' ')
    gone=$(grep -cE 'peer [0-9]+ (timed out|its link broke)' "$f")
    printf '%-5s barrier acks sent in its last 10 s: %s, peers lost: %s\n' \
        "$n" "$acks" "$gone"
    # the link statistics (every 5 s): unreliable in = car state packets of a match
    grep "rtt" "$f" | tail -2 | sed "s/^[0-9.]* roadkill net:/     /"
done

# Who left the car select with which car: the car select's own answer to each pick
# (src/rt/bind_match_mt2_net.c logs net_join's result; 2 = the car is ours). Two players with
# one car is the desync; the exit status is 1 then.
echo
echo "== cars"
for n in $names; do
    awk -v who="$n" '
        / local player / { for (i = 1; i <= NF; i++) if ($i == "player") me = $(i + 1) }
        /car select: car .* answer/ { print who, me, ($NF == 2 ? "took car" : "refused car"), $(NF - 3) }
    ' "$out/$n/stderr.log"
done | tee "$out/cars.txt"
dup=$(awk '$3 == "took" { print $5 }' "$out/cars.txt" | sort | uniq -d | tr '\n' ' ')
if [ -n "$dup" ]; then
    echo "DESYNC: car(s) ${dup% } taken by more than one player"
    exit 1
fi
echo "cars: no car taken twice"
