# tools/netplay/keys.sh: the three key scripts run.sh gives its instances (sourced by it).
#
# Frames are presented frames, about 60 a second (TM2_KEYS, src/host/win32_keys.c). The
# joiners start JOIN_DELAY and 2 x JOIN_DELAY seconds after the host, so a moment meant to be
# the same on every machine (the car picks) is written as the host's frame and shifted by d.
# Frame counts drift a little between instances: J1_SHIFT / J2_SHIFT (frames, may be negative)
# move a joiner's pick; the stamped logs show how far apart the picks really were.
d=$((JOIN_DELAY * 60))
J1_SHIFT=${J1_SHIFT:-0}
J2_SHIFT=${J2_SHIFT:-0}

# Wall time (host frames): 1100 Multi Player, 1600 New Game, 2100 Start (hosting); the joiners
# join and press Ready by about 4000; the host's Play Game at PLAY, the car picks at PICK.
PLAY=${PLAY:-4800}
PICK=${PICK:-5700}

# The host: Multi Player, New Game, Start (the host screen's defaults), Play Game in the lobby.
HOST_KEYS="1100:Right,1140:Return,1600:click/320/460,2100:click/85/460,$PLAY:click/85/460"
# A joiner: Multi Player, Join Game, the session, Join, Ready in the lobby.
JOIN_BASE="1100:Right,1140:Return,1600:click/85/460,2000:click/60/90,2500:click/85/460,3000:click/85/460"
p1=$((PICK - d + J1_SHIFT))
p2=$((PICK - 2 * d + J2_SHIFT))

case "$SCENARIO" in
same)
    # Both joiners take the car the wheel opens on at the same moment, the host the next one.
    # 4 s later each joiner tries the car two to the left: the one told "car is already
    # selected" is still on the wheel and takes it, as a player would (the winner is on the
    # wait screen, where these keys do nothing).
    HOST_KEYS="$HOST_KEYS,$((PICK - 60)):Right,$PICK:Return"
    J1_KEYS="$JOIN_BASE,$p1:Return,$((p1 + 240)):Left,$((p1 + 270)):Left,$((p1 + 300)):Return"
    J2_KEYS="$JOIN_BASE,$p2:Return,$((p2 + 240)):Left,$((p2 + 270)):Left,$((p2 + 300)):Return"
    ;;
distinct)
    HOST_KEYS="$HOST_KEYS,$PICK:Return"
    J1_KEYS="$JOIN_BASE,$((p1 - 60)):Right,$p1:Return"
    J2_KEYS="$JOIN_BASE,$((p2 - 60)):Left,$p2:Return"
    ;;
*)
    echo "SCENARIO: same or distinct" >&2
    exit 2
    ;;
esac
