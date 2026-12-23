// Adapted from kyleckroeger/moh-frontline-decomp (CC0). See docs/research/frontline-runtime.md.
#include "PathTrack.h"

/* Inferred word view of PATHCELLVIEW. Adapted from Frontline's PATHTRANS. */
typedef struct PATHTRANSITIONVIEW {
    signed int volume : 8;
    unsigned int flags : 8;
    signed int node : 16;
} PATHTRANSITIONVIEW;

/* Inferred helpers: the bits of a project state's id that name its song and its project. */
static __inline__ unsigned int songof(unsigned int id) { return id & 0x0f000000; }
static __inline__ unsigned int projectof(unsigned int id) { return id & 0xf0000000; }

int PATH_event(unsigned int handle, short id, int flags) {
    PATHEVENTVIEW event;
    int i, j, k, index;
    unsigned int songbit;
    PATHMAPVIEW* map;
    PATHTRANSITIONVIEW record;
    int pos = 16;
    int forceStart = flags & 0x40;
    int forceType = flags & 0x20;
    if (!inited || pfactive || !PATHI_switchproject(0xffffffff))
        return -18;
    songbit = 0x01000000 << ((id >> 8) & 15);
    id = (unsigned char)id;
    for (i = 0; i < 4; i++) {
        if (pfstates[i].map && (pfstates[i].id & songbit) && (songof(pfstates[i].id) & handle)
            && (projectof(pfstates[i].id) & handle)) {
            if (PATHI_switchproject((unsigned char)i)) {
                if (id >= pfstate->map->events)
                    break;
                event.node = id;
                event.active = flags;
                event.type = 0;
                event.started = 0;
                event.bit = 0;
                event.value0c = 0;
                event.value10 = 0;
                event.pending = -1;
                PATHI_getmastertrack();
                for (j = 0; j < 24; j++) {
                    if (pfstate->tracks[j] && (((int)handle >> j) & 1)) {
                        map = pfstate->map;
                        index = (j * map->events + id) * map->beats;
                        record = ((PATHTRANSITIONVIEW*)pfstate->cells)[pfstate->table28[index]];
                        for (k = 0; k < pfstate->map->beats; k++) {
                            record = ((PATHTRANSITIONVIEW*)pfstate->cells)[pfstate->table28[index]];
                            if ((record.flags & 3) || record.volume >= 0)
                                break;
                        }
                        if ((record.flags & 3) || record.volume >= 0)
                            event.pending -= 1 << j;
                        if (forceType || (record.flags & 0x80))
                            event.type = 1;
                        if (forceStart || (record.flags & 0x40))
                            event.started = 1;
                    }
                }
                if (pfstate->leader == -1)
                    event.type = 1;
                if (flags < 0) {
                    PATHI_eventrestore(id);
                    break;
                }
                for (k = 0; k < 16; k++) {
                    if (!pfstate->events[k].pending || (signed char)pfstate->events[k].active < flags) {
                        pos = k;
                        break;
                    }
                }
                if (pos >= 16)
                    continue;
                for (k = 15; k > pos; k--)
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
        }
    }
    pfactive = 0;
    pfstate = 0;
    return 0;
}
