// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
// Related control flow in the CC0 Frontline PATHI_eventstart draft.
#include "PathTrack.h"
#include <stddef.h>

extern "C" int PATHI_eventstart(int index) {
    PATHTRACKVIEW* track = pfstate->tracks[index];
    PATHNODEVIEW* entry;
    int node;
    int event = pfstate->events[0].node;
    int result = 0;
    int beat = 1;
    if (track->latency > 49)
        beat = -1;
    if (!pfstate->events[0].type && !PATHX_readyfornewrequest(track->xtrack))
        return -1;

    PATHTRACKVIEW saved = *track;
    // Two four-byte transition records at +20 and +24. On this target
    // bit 15 of the packed word is the sign bit of the current node.
    unsigned int back;
    memcpy(&back, (unsigned char*)track + offsetof(PATHTRACKVIEW, baseVolume), sizeof(back));
    PATHCELLVIEW cell;
    memcpy(&cell, &back, sizeof(cell));
    cell.kind = 0;
    if (event < 0) {
        node = ~event;
        entry = (PATHNODEVIEW*)((int*)pfstate->map + pfstate->nodemap[node]);
        track->node = PATHI_enternode(track->node, node, track->control);
        result = PATHI_queuenode(track, pfstate->events[0].type);
        if (!entry->sample)
            track->current = entry;
    } else {
        node = PATHI_eventnode(event, &track->index, &cell);
        if (pfstate->events[0].started)
            cell.kind |= 64;
        if (cell.flags < 0x80) {
            if (!(cell.kind & 4)) {
                track->baseVolume = cell.flags;
                track->event = event;
                memcpy((unsigned char*)track + offsetof(PATHTRACKVIEW, savedVolume), &back, sizeof(back));
            } else {
                track->mode = 0;
                track->restoreNode = -1;
                track->event = -1;
            }
        }
        if (cell.kind & 64) {
            track->savedMode |= 64;
            if (track->node >= 0) {
                result = -1;
                goto done;
            }
            track->baseVolume = 0;
        }
        if (!(cell.kind & 3)) {
            result = -1;
        } else {
            track->start = 0;
            track->unknown07 = 0;
            if (node >= 0) {
                if (!(cell.kind & 4)) {
                    track->mode = track->current ? 1 : 2;
                    track->event = event;
                    track->restoreNode = node;
                } else {
                    track->mode = 0;
                    track->restoreNode = -1;
                    track->event = -1;
                }
                node = PATHI_enternode(track->node, node, track->control);
            }
            if (node >= 0) {
                entry = (PATHNODEVIEW*)((int*)pfstate->map + pfstate->nodemap[node]);
                if (index != pfstate->leader)
                    beat = PATHI_choosebeat(entry, track->current, &track->start, 0);
                track->node = node;
                track->beat = beat;
                if (track->start > 0) {
                    track->start += milliseconds;
                    if ((unsigned int)pfstate->events[0].value10 < (unsigned int)track->start)
                        pfstate->events[0].value10 = track->start;
                } else {
                    result = PATHI_queuenode(track, pfstate->events[0].type);
                }
            } else {
                if (!(back & 0x8000)) {
                    if (pfstate->events[0].type) {
                        PATHX_stop(track->xtrack);
                    } else if ((unsigned int)pfstate->events[0].value0c < (unsigned int)pfstate->events[0].value10) {
                        pfstate->events[0].value0c = pfstate->events[0].value10;
                        *track = saved;
                        return -1;
                    }
                }
                track->current = 0;
                track->request = -1;
                track->node = -1;
            }
        }
    }
done:
    pfstate->events[0].pending |= 1 << track->index;
    if (result < 0) {
        if (cell.flags & 128)
            *track = saved;
        return -1;
    }
    return track->node;
}
