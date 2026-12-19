// Adapted from kyleckroeger/moh-frontline-decomp (CC0). See docs/research/frontline-runtime.md.
#include "PathTrack.h"

extern "C" int PATH_addmapfile(PATHMAPVIEW* map) {
    int slot = 4;
    int result = -1;

    if (!inited)
        PATHI_init();
    if (pfactive)
        return -18;
    int voice = map->voice;
    int count = 0;
    for (int i = 0; i < 4; i++) {
        if (!pfstates[i].map) {
            if (slot == 4)
                slot = i;
        } else if (pfstates[i].map->voice == voice) {
            count++;
        }
    }

    if (slot < 4 && map->magic == 0x50464478 && (map->version & 0xffff0000) == 0x03020000) {
        pfstates[slot].map = map;
        pfstates[slot].id = (0x01000000u << voice) | (0x10000000u << count);
        PATHI_switchvoice(pfstates[slot].id);
        result = voice;

        pfstate->nodemap = pfstate->map->nodemapStart;
        pfstate->nodemapEnd = pfstate->nodemap + pfstate->map->nodes;
        PATHNODEVIEW* node = (PATHNODEVIEW*)((int*)pfstate->map + pfstate->nodemap[pfstate->map->nodes - 1]);
        int cells = pfstate->map->events * pfstate->map->beats * pfstate->map->columns;
        unsigned char* first = (unsigned char*)node->branch;
        pfstate->table28 = first + node->branches * 4;
        cells = (cells + 3) & ~3;
        pfstate->cells = (PATHCELLVIEW*)(pfstate->table28 + cells);
        pfstate->routes = (int*)(pfstate->cells + pfstate->map->cellCount);
        pfstate->columnsData = (int*)pfstate->map + pfstate->routes[pfstate->map->routeCount];
        pfstate->samples = (PATHSAMPLEVIEW*)(pfstate->columnsData + pfstate->map->columns);
        pfstate->events[0].pending = 0;
        pfstate->events[1].pending = 0;
        pfstate->window = 50;
        pfstate->timerWindow = 10;
        pfstate->fadeTime = 1000;
        pfstate->unknown14 = 0;
    }

    pfactive = 0;
    pfstate = 0;
    return result;
}
