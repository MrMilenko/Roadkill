/*
 * host/qol/net_cars.c: [gameplay] net_host_cars (host/qol/qol.h, docs/QOL.md). Port code, not
 * from the original game. The guard itself is a marked branch in the car ask handler
 * (src/match/mt2_net.c, kind 4); the switch is part of the network compatibility word.
 */
#include "host/qol/qol.h"

#include "host/settings/settings.h"

int qol_net_host_cars(void)
{
    static int v = -1;
    if (v < 0) v = settings_bool("gameplay.net_host_cars", 0);
    return v;
}
