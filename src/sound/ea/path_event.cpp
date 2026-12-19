// Adapted from kyleckroeger/moh-frontline-decomp (CC0). See docs/research/frontline-runtime.md.
#ifdef DECOMP_COMPARE
#include "PathTrack.h"

extern "C" int PATH_event(unsigned int handle, unsigned int id, int flags) {
    PATHEVENTVIEW event;
    int pos = 16;
    int forceStart = flags & 0x40;
    int forceType = flags & 0x20;
    if (!inited || pfactive || !PATHI_switchproject(0xffffffff))
        return -18;

    unsigned int voice = 0x01000000u << ((id >> 8) & 15);
    int eventNum = id & 0xff;
    for (unsigned int i = 0; i < 4; i++) {
        if (!pfstates[i].map || !(voice & pfstates[i].id) || !((pfstates[i].id & 0x0f000000) & handle)
            || !((pfstates[i].id & 0xf0000000) & handle) || !PATHI_switchproject((unsigned char)i))
            continue;
        if (eventNum >= pfstate->map->events)
            break;

        event.node = eventNum;
        event.active = flags;
        event.type = 0;
        event.started = 0;
        event.bit = 0;
        event.value0c = 0;
        event.value10 = 0;
        event.pending = -1;
        PATHI_getmastertrack();
        for (int j = 0; j < 24; j++) {
            if (pfstate->tracks[j] && (handle & (1 << j))) {
                PATHMAPVIEW* map = pfstate->map;
                int index = (j * map->events + eventNum) * map->beats;
                // Transition words store signed volume in byte 0 and flags in byte 1.
                int record = ((int*)pfstate->cells)[pfstate->table28[index]];
                // The target rechecks the same cell on each beat.
                for (int beat = 0; beat < pfstate->map->beats; beat++) {
                    record = ((int*)pfstate->cells)[pfstate->table28[index]];
                    if (((record >> 16) & 3) || (record >> 24) >= 0)
                        break;
                }
                if (((record >> 16) & 3) || (record >> 24) >= 0)
                    event.pending -= 1 << j;
                if (forceType || ((record >> 16) & 0x80))
                    event.type = 1;
                if (forceStart || ((record >> 16) & 0x40))
                    event.started = 1;
            }
        }
        if (pfstate->leader == -1)
            event.type = 1;
        if (flags < 0) {
            PATHI_eventrestore(eventNum);
            break;
        }

        for (int k = 0; k < 16; k++) {
            if (!pfstate->events[k].pending || (signed char)pfstate->events[k].active < flags) {
                pos = k;
                break;
            }
        }
        if (pos >= 16)
            continue;
        for (int k = 15; k > pos; k--)
            pfstate->events[k] = pfstate->events[k - 1];
        pfstate->events[pos] = event;
        if (event.active == 2) {
            pfstate->events[pos].type = 1;
            pfstate->events[pos].active = 1;
            if (pos == 0) {
                pfactive = 0;
                pfstate = 0;
                PATH_stop(0xffffffff);
                PATH_pause(0xffffffff, 0);
            }
        }
    }

    pfactive = 0;
    pfstate = 0;
    return 0;
}
#endif
