// The music path player: project states, their tracks and events, and the calls the game makes.
// The file name is Frontline's (path.c); this program has no record of it.
// Three functions are adapted from kyleckroeger/moh-frontline-decomp (CC0), and PATHI_eventstart follows
// its draft there; see docs/research/frontline-runtime.md and docs/Sound.md.
#include "PathTrack.h"
#include <stddef.h>


int PATHI_init(void) {
    int i;
    int j;
    if (pfactive)
        return -18;
    for (i = 0; i < 4; i++) {
        pfstates[i].map = 0;
        for (j = 23; j >= 0; j--)
            pfstates[i].tracks[j] = 0;
    }
    inited = 1;
    pfstate = 0;
    paused = 0;
    return 0;
}

unsigned int PATHI_switchproject(unsigned int index) {
    if (!pfactive)
        pfactive = -1;
    if (index <= 3 && pfstates[index].map) {
        unsigned int id = pfstates[index].id;
        pfstate = &pfstates[index];
        pfactive = id;
        return id;
    }
    if (index != -1)
        pfactive = 0;
    return pfactive;
}

unsigned int PATHI_switchvoice(unsigned int voice) {
    int i;
    for (i = 0; i < 4; i++) {
        if (pfstates[i].map && pfstates[i].id == voice)
            return PATHI_switchproject(i);
    }
    return 0;
}

void PATHI_sortprojects(void) {
    int i;
    int j;
    PATHSTATEVIEW temp;

    for (i = 0; i < 4; i++) {
        for (j = i + 1; j < 4; j++) {
            if ((int)pfstates[i].id > (int)pfstates[j].id) {
                temp = pfstates[i];
                pfstates[i] = pfstates[j];
                pfstates[j] = temp;
            }
        }
    }
}

// Track lookup and counts, the leading track, volume
// updates and fade completion, node entry and routing, and the event grid's cells.
int PATHI_destroyall(void) {
    PATH_destroy(-1);
    inited = 0;
    pfactive = 0;
    return 0;
}

PATHTRACKVIEW* PATHI_gettrackptr(unsigned int handle) {
    int i;
    int j;
    unsigned int id;
    unsigned int project = handle & 0xf0000000;
    unsigned int song = handle & 0x0f000000;
    int mask = handle & 0xffffff;
    for (i = 0; i < 4; i++) {
        id = pfstates[i].id;
        if (pfstates[i].map && (id & project) && (id & song)) {
            for (j = 0; j < 24; j++) {
                if (mask >> j & 1)
                    return pfstates[i].tracks[j];
            }
        }
    }
    return 0;
}

void PATHI_getmastertrack(void) {
    int j;
    pfstate->latency = 0;
    pfstate->leader = -1;
    for (j = 0; j < 24; j++) {
        PATHTRACKVIEW* track = pfstate->tracks[j];
        if (track && !track->paused) {
            int active = 0;
            if (track->node >= 0 && track->current)
                active = 1;
            if (active && pfstate->latency < track->latency) {
                pfstate->latency = track->latency;
                pfstate->leader = j;
            }
        }
    }
}

int PATHI_numtracks(unsigned int handle) {
    int count = 0;
    int i;
    int j;
    for (i = 0; i < 4; i++) {
        if ((handle & (0x1000000 << i)) && pfstates[i].map) {
            for (j = 0; j < 24; j++) {
                if (pfstates[i].tracks[j])
                    count++;
            }
        }
    }
    return count;
}

void PATHI_setvolumes(int mask) {
    int j;
    for (j = 0; j < 24; j++) {
        PATHTRACKVIEW* track = pfstate->tracks[j];
        if (track && (mask >> j & 1)) {
            if (track->node >= 0) {
                int volume = track->baseVolume * track->volume / 100;
                if (track->fadeVolume >= 0) {
                    if (track->fadeVolume * track->volume / 100 != PATHX_getvolume(track->xtrack))
                        continue;
                    if (!track->fadeVolume) {
                        PATHX_stop(track->xtrack);
                        track->node = -1;
                        goto clear;
                    }
                }
                PATHX_volume(track->xtrack, volume);
            clear:
                track->fadeVolume = -1;
            }
        }
    }
}

int PATHI_sampleoffset(int node) {
    int offset = 0;
    int sample;
    if (node < 0 || node >= pfstate->map->nodes)
        return 0;
    sample = *(short*)((int*)pfstate->map + pfstate->nodemap[node]);
    if (sample > 0)
        offset = pfstate->samples[sample - 1].offset;
    return offset;
}

int PATHI_nextnode(int node, int value) {
    int result = -1;
    PATHNODEVIEW* entry = (PATHNODEVIEW*)((int*)pfstate->map + pfstate->nodemap[node]);
    PATHBRANCHVIEW* branch = entry->branch;
    PATHTRACKVIEW* track = pfstate->tracks[entry->track];
    short k;
    if (track->loopnode == node) {
        value = track->loopcount & 0x7f;
        if (entry->loops > 0) {
            if (--track->loopcount == -1)
                track->loopnode = -1;
        }
    }
    for (k = 0; k < entry->branches; k++) {
        if (value >= branch[k].low && value <= branch[k].high) {
            result = branch[k].node;
            break;
        }
    }
    return result;
}

short PATHI_enternode(int from, int node, int value) {
    int current = (short)PATHI_routenode(from, node);
    PATHNODEVIEW* entry = (PATHNODEVIEW*)((int*)pfstate->map + pfstate->nodemap[current]);
    PATHTRACKVIEW* track = pfstate->tracks[entry->track];
    while (entry->sample <= 0) {
        if (entry->sample == 0) {
            track->current = entry;
            if (songprogress)
                songprogress(pfactive, current);
        } else if (entry->sample == -1) {
            if (entry->loops && current != track->loopnode) {
                track->loopcount = entry->loops;
                track->loopnode = current;
            }
        }
        current = PATHI_nextnode(current, value);
        current = (short)PATHI_routenode(from, current);
        entry = (PATHNODEVIEW*)((int*)pfstate->map + pfstate->nodemap[current]);
    }
    return PATHI_routenode(from, current);
}

int PATHI_routenode(int from, int node) {
    int route;
    int start;
    int count;
    int* pair;
    int i;
    if (from < 0)
        return node;
    route = ((PATHNODEVIEW*)(pfstate->nodemap[from] * 4 + (char*)pfstate->map))->route;
    if (!route)
        return node;
    start = pfstate->routes[route - 1];
    count = pfstate->routes[route] - start;
    pair = (int*)pfstate->map + start;
    for (i = 0; i < count; i++) {
        int value = pair[i];
        if (node == value >> 16)
            node = value & 0xffff;
    }
    return node;
}

int PATHI_eventstate(int beat, int index, PATHCELLVIEW* cell) {
    PATHNODEVIEW* entry = 0;
    PATHTRACKVIEW* track = pfstate->tracks[index];
    int position;
    if (track && track->node >= 0)
        entry = (PATHNODEVIEW*)((int*)pfstate->map + pfstate->nodemap[track->node]);
    position = index * pfstate->map->beats * pfstate->map->events + beat * pfstate->map->beats;
    if (pfstate->leader < 0)
        PATHI_getmastertrack();
    if (pfstate->leader >= 0 && !entry) {
        int node = pfstate->tracks[pfstate->leader]->node;
        if (node)
            entry = (PATHNODEVIEW*)((int*)pfstate->map + pfstate->nodemap[node]);
    }
    if (entry)
        position += entry->beat & 0x7f;
    *cell = pfstate->cells[pfstate->table28[position]];
    if (cell->node >= 0) {
        entry = (PATHNODEVIEW*)((int*)pfstate->map + pfstate->nodemap[cell->node]);
        if (entry->beat & 0x80)
            cell->kind |= 4;
    }
    return (short)position;
}

int PATHI_eventnode(int beat, unsigned char* index, PATHCELLVIEW* out) {
    PATHCELLVIEW cell;
    if (PATHI_eventstate(beat, *index, &cell) < 0)
        return -1;
    if (cell.kind & 3)
        *out = cell;
    else if (!(cell.flags & 0x80))
        *out = cell;
    return cell.node;
}

int PATHI_eventstart(int index) {
    PATHTRACKVIEW* track = pfstate->tracks[index];
    PATHNODEVIEW* entry;
    int node;
    int event = pfstate->events[0].node;
    int result = 0;
    int beat = 1;
    PATHTRACKVIEW saved;
    unsigned int back;
    PATHCELLVIEW cell;
    if (track->latency > 49)
        beat = -1;
    if (!pfstate->events[0].type && !PATHX_readyfornewrequest(track->xtrack))
        return -1;

    saved = *track;
    // Two four-byte transition records at +20 and +24. On this target
    // bit 15 of the packed word is the sign bit of the current node.
    memcpy(&back, (unsigned char*)track + offsetof(PATHTRACKVIEW, baseVolume), sizeof(back));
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

// Ending an event on the tracks that hold it, restoring
// their volume, then stopping them or re-entering their saved node.
void PATHI_eventrestore(int event) {
    int j;
    for (j = 0; j < 24; j++) {
        PATHTRACKVIEW* track = pfstate->tracks[j];
        if (track && track->current && event >= 0 && track->event == event) {
            int volume = track->savedVolume & 0x7f;
            PATHX_volume(track->xtrack, volume * track->volume / 100);
            track->baseVolume = volume;
            if (track->mode & 2) {
                track->request = -1;
                track->node = -1;
                track->start = 0;
                track->current = 0;
            } else if (track->mode & 1) {
                int beat;
                track->node = PATHI_enternode(0, track->restoreNode, track->control);
                track->savedMode = track->mode;
                beat = 1;
                if (track->latency > 49)
                    beat = -1;
                track->start = 0;
                track->beat = beat;
                PATHI_queuenode(track, 0);
            }
            track->event = -1;
        }
    }
}

// Setting a queued event's deadline, and moving a track
// to its next node, restoring the track if the node cannot be queued.
void PATHI_eventdeadline(unsigned int handle, int node, int value) {
    int i;
    int j;
    for (i = 0; i < 4; i++) {
        if (handle & (0x1000000 << i)) {
            PATHEVENTVIEW* event = pfstates[i].events;
            for (j = 0; j < 16; j++) {
                if (event[j].pending && event[j].node == node)
                    event[j].value0c = value;
            }
        }
    }
}

void PATHI_seeknextnode(int index) {
    int node = -1;
    PATHTRACKVIEW* track = pfstate->tracks[index];
    PATHTRACKVIEW saved = *track;
    int beat = 1;
    PATHNODEVIEW* entry = (PATHNODEVIEW*)((int*)pfstate->map + pfstate->nodemap[track->node]);
    if (track->latency > 49)
        beat = -1;
    if (track->beat > 0 && track->beat <= entry->beatlen * entry->beatnum) {
        node = track->node;
        beat = track->beat;
    } else if (track->node >= 0) {
        node = PATHI_nextnode(track->node, track->control);
    }
    if (node >= 0)
        node = PATHI_enternode(track->node, node, track->control);
    track->node = node;
    track->beat = beat;
    track->start = 0;
    if (PATHI_queuenode(track, 0) < 0)
        *track = saved;
}

// Queuing a track's node on its stream and recording it in
// the track's ring, and choosing the beat a node should start on relative to the leading track.
int PATHI_queuenode(PATHTRACKVIEW* track, int flag) {
    int priority = 100;
    int beat;
    if (track->node >= 0) {
        int remaining = PATHI_timeremaining(track);
        int volume;
        PATHNODEVIEW* entry;
        if (track->latency > 49) {
            if (remaining <= 0) {
                if (!track->time)
                    track->time = milliseconds;
                if (track->start > 0)
                    track->time = track->start;
                priority = -1;
            }
            track->beat = -1;
        } else if (track->beat <= 0) {
            track->beat = 1;
        }
        beat = track->beat;
        if (pfstate->events[0].pending && remaining)
            volume = -1;
        else
            volume = (signed char)(track->baseVolume * track->volume / 100);
        track->request = PATHX_queuefile(track->xtrack, priority, track->name, PATHI_sampleoffset(track->node), volume,
                                         track->beat, flag);
        entry = (PATHNODEVIEW*)((int*)pfstate->map + pfstate->nodemap[track->node]);
        track->beatlength = track->length = pfstate->samples[entry->sample - 1].length;
        if (entry->beatnum)
            track->length = track->length / entry->beatnum;
        if (entry->beatlen)
            track->beatlength = track->beatlength / (entry->beatlen * entry->beatnum);
        if (track->latency <= 49) {
            PATHTRACKVIEW* leader = pfstate->tracks[pfstate->leader];
            if (leader && track != leader && track->current->sync == -1) {
                int length;
                int time = PATHI_timetonextstreambeat(leader, &length);
                if (time < track->beatlength / 2)
                    time += length;
                track->start = milliseconds + time;
            } else {
                track->start = 0;
            }
            track->time = 0;
            if (track->beat++ >= entry->beatlen * entry->beatnum)
                track->beat = 0;
        }
    } else {
        track->request = -1;
        if (track->current)
            PATHI_eventrestore(track->event);
        return 0;
    }
    if (track->request >= 0) {
        PATHQUEUEVIEW* queue = &track->queue[track->queueindex];
        PATHNODEVIEW* entry = (PATHNODEVIEW*)((int*)pfstate->map + pfstate->nodemap[track->node]);
        queue->request = track->request;
        queue->node = track->node;
        queue->length = pfstate->samples[entry->sample - 1].length;
        queue->beat = beat;
        if (++track->queueindex >= track->queued)
            track->queueindex = 0;
    }
    return track->request;
}

int PATHI_choosebeat(PATHNODEVIEW* node, PATHNODEVIEW* sync, int* start, int* end) {
    int position;
    int remaining;
    PATHNODEVIEW* current;
    int newBeat;
    PATHTRACKVIEW* leader;
    PATHSAMPLEVIEW newSample;
    PATHSAMPLEVIEW leaderSample;
    int leaderBeat;
    PATHTRACKVIEW* track;
    int direction;
    int total;
    int now;
    int mode;
    *start = 0;
    if (pfstate->leader < 0)
        return 0;
    leader = pfstate->tracks[pfstate->leader];
    if (!leader->current || !sync->sync)
        return 0;
    current = (PATHNODEVIEW*)((int*)pfstate->map + pfstate->nodemap[leader->node]);
    newSample = pfstate->samples[node->sample - 1];
    leaderSample = pfstate->samples[current->sample - 1];
    leaderBeat = leaderSample.length;
    if (current->beatlen)
        leaderBeat /= current->beatlen * current->beatnum;
    newBeat = newSample.length;
    if (node->beatlen)
        newBeat /= node->beatlen * node->beatnum;
    PATHX_status(leader->xtrack, &position, &remaining);
    if (position < 0 || remaining < 0)
        return 0;
    if (leader->beat > 0) {
        int beats = current->beatlen * current->beatnum + 1;
        remaining += leader->beatlength * (beats - leader->beat);
        position = leaderSample.length - remaining;
    }
    track = pfstate->tracks[node->track];
    direction = 1;
    total = remaining;
    now = position + track->latency;
    if (track->latency > 49)
        direction = -1;
    mode = sync->sync;
    if (mode == 127) {
        *start = total - newSample.length;
        if (*start < track->latency) {
            do {
                *start += leaderSample.length;
            } while (*start < track->latency);
        }
    } else if (mode == -1) {
        int beat;
        now = now % newSample.length;
        beat = now / newBeat;
        direction = beat + 2;
        *start = (beat + 1) * newBeat - now;
        if (end)
            *end = *start + leaderBeat;
    } else if (current->beatlen && sync->first && sync->step) {
        leaderBeat = (int)((float)leaderBeat * ((float)current->sync / (float)mode));
        *start = (sync->first - 1) * leaderBeat;
        if (*start < now) {
            do {
                *start += sync->step * leaderBeat;
            } while (*start < now);
        }
        *start -= position;
    }
    return direction;
}

// Time to a track's next stream beat and the time left
// in its queue.
int PATHI_timetonextstreambeat(PATHTRACKVIEW* track, int* length) {
    int position;
    int remaining;
    PATHNODEVIEW* entry;
    int beat;
    int result;
    if (!track)
        return 0;
    entry = (PATHNODEVIEW*)((int*)pfstate->map + pfstate->nodemap[track->node]);
    beat = pfstate->samples[entry->sample - 1].length;
    if (entry->beatlen)
        beat /= entry->beatlen * entry->beatnum;
    PATHX_status(track->xtrack, &position, &remaining);
    result = remaining % beat;
    if (length)
        *length = beat;
    return result;
}

int PATHI_timeremaining(PATHTRACKVIEW* track) {
    int total = 0;
    unsigned int i;
    for (i = 0; i < track->queued; i++) {
        int request = track->queue[i].request;
        if (request >= 0) {
            int remaining = PATHX_timeremaining(track->xtrack, request);
            if (remaining < 0)
                total += track->queue[i].length;
            else
                total += remaining;
        }
    }
    return total;
}

// One service pass over a project's tracks, starting events,
// moving tracks to their next nodes, and popping the event queue when every track has taken it.
void PATHI_service(int index, int master) {
    int window;
    PATHEVENTVIEW* event;
    int half;
    int j;
    int deadline;
    int difference;
    if (bankservice == 66)
        window = pfstate->timerWindow;
    else
        window = pfstate->window;
    event = &pfstate->events[0];
    if (event->pending && pfstate->leader == -1 && !event->started)
        event->type = 1;
    half = window / 2;
    for (j = 0; j < 24; j++) {
        PATHTRACKVIEW* track;
        int now;
        int playing;
        int active;
        int waiting;
        int eventWaiting;
        int remaining;
        if ((pfstate->leader == j) != master)
            continue;
        track = pfstate->tracks[j];
        if (!track || track->paused)
            continue;
        if ((track->latency <= 49) != (bankservice == 66))
            continue;
        now = milliseconds + track->latency;
        playing = 0;
        if (track->node >= 0 && track->current)
            playing = 1;
        active = playing;
        waiting = 0;
        if (event->pending) {
            if (event->pending >> j & 1)
                waiting = 0;
            else
                waiting = 1;
        }
        eventWaiting = waiting;
        if (waiting) {
            if (!active && !event->bit && !event->value0c) {
                if ((event->pending | 1 << j) == -1)
                    event->type = 1;
            }
        }
        if (waiting) {
            if (event->type || event->value0c) {
                int until = 0;
                if (event->value0c)
                    until = event->value0c - now;
                if (until <= window) {
                    if (event->started && !active)
                        track->time = event->value0c;
                    if (PATHI_eventstart(j) < 0)
                        continue;
                    active = 1;
                }
            }
        }
        if (!active)
            continue;
        if (track->time) {
            if (track->time > milliseconds + half)
                continue;
            if (track->savedMode & 64) {
                int fadeTime;
                unsigned int handle;
                unsigned int other;
                PATHTRACKVIEW* source;
                track->time = 0;
                fadeTime = pfstate->fadeTime;
                handle = pfstate->id + (1 << j);
                other = handle ^ 0xf0000000;
                source = PATHI_gettrackptr(other);
                if (source) {
                    pfstate = 0;
                    pfactive = 0;
                    track->baseVolume = source->baseVolume;
                    track->volume = source->volume;
                    PATH_fade(handle, source->baseVolume, fadeTime);
                    PATH_fade(other, 0, fadeTime);
                    PATH_volume(other, 0);
                    PATHI_switchproject(index);
                }
            }
            PATHX_modifyhold(track->xtrack, 0);
            track->time = 0;
            continue;
        }
        if (!waiting || event->type) {
            if (!PATHX_readyfornewrequest(track->xtrack))
                continue;
        }
        remaining = PATHI_timeremaining(track);
        if (waiting && !event->type) {
            PATHNODEVIEW* entry;
            int total;
            int end;
            eventWaiting = 0;
            entry = (PATHNODEVIEW*)((int*)pfstate->map + pfstate->nodemap[track->node]);
            total = remaining;
            if (track->beat > 0) {
                int beats = entry->beatlen * entry->beatnum + 1;
                total = remaining + track->beatlength * (beats - track->beat);
            }
            end = milliseconds + total;
            deadline = event->value0c;
            difference = deadline - end;
            if (difference < 0)
                difference = -difference;
            if (end > deadline || (event->bit == j && difference > 10)) {
                event->value0c = end;
                event->bit = j;
                if (event->started)
                    PATHI_eventdeadline(-1, event->node, end);
            }
        }
        if (track->start > 0 ? track->start > (now += window) : remaining > track->latency)
            continue;
        if (eventWaiting && track->beat <= 0) {
            if (PATHI_eventstart(j) >= 0)
                continue;
        }
        if (!track->fadeVolume && !PATHX_getvolume(track->xtrack)) {
            PATHX_stop(track->xtrack);
            track->node = -1;
            track->fadeVolume = -1;
        } else {
            PATHI_seeknextnode(j);
        }
    }
    if (event->pending == -1 && !master && (unsigned int)event->value10 < (unsigned int)milliseconds) {
        int k;
        PATHI_setvolumes(0xffffff);
        for (k = 0; k < 15; k++)
            pfstate->events[k] = pfstate->events[k + 1];
        pfstate->events[15].pending = 0;
    }
}

// The service task, which runs each active project's
// leading and other tracks, and the timer entry that runs it.
void PATHI_servicetask(void) {
    if (!paused && inited && !pfactive && PATHI_switchproject(-1)) {
        unsigned char i;
        milliseconds = PATHX_milliseconds();
        for (i = 0; i <= 3; i++) {
            if (pfstates[i].map && PATHI_switchproject(i)) {
                PATHI_getmastertrack();
                PATHI_service(i, 1);
                PATHI_service(i, 0);
            }
        }
        bankservice = 32;
        pfactive = 0;
        pfstate = 0;
    }
}

void PATHI_servicetimer(void) {
    bankservice = 66;
    PATHI_servicetask();
}

int PATH_addmapfile(PATHMAPVIEW* map) {
    int slot = 4;
    int result = -1;
    int voice;
    int count;
    int i;
    // The original keeps this line, unused, between the constants of PATHI_choosebeat and
    // PATH_createtrackfrombuf; which function holds it is a guess.
    const char* author = "PATHAUTH:  Barton Jaques,edited by Dave cham for MOH3";

    if (!inited)
        PATHI_init();
    if (pfactive)
        return -18;
    voice = map->voice;
    count = 0;
    for (i = 0; i < 4; i++) {
        if (!pfstates[i].map) {
            if (slot == 4)
                slot = i;
        } else if (pfstates[i].map->voice == voice) {
            count++;
        }
    }

    if (slot < 4 && map->magic == 0x50464478 && (map->version & 0xffff0000) == 0x03020000) {
        PATHNODEVIEW* node;
        int cells;
        unsigned char* first;
        pfstates[slot].map = map;
        pfstates[slot].id = (0x01000000u << voice) | (0x10000000u << count);
        PATHI_switchvoice(pfstates[slot].id);
        result = voice;

        pfstate->nodemap = pfstate->map->nodemapStart;
        pfstate->nodemapEnd = pfstate->nodemap + pfstate->map->nodes;
        node = (PATHNODEVIEW*)((int*)pfstate->map + pfstate->nodemap[pfstate->map->nodes - 1]);
        cells = pfstate->map->events * pfstate->map->beats * pfstate->map->columns;
        first = (unsigned char*)node->branch;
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

// PATH_createtrackfrombuf without a bank's data.
int PATH_createtrack(unsigned int handle, int slot, char* name, unsigned int latency, struct SNDPLAYOPTS* opts, int count,
                     int streamSize, char* buffer, int size) {
    return PATH_createtrackfrombuf(handle, slot, name, latency, opts, count, streamSize, buffer, size, 0);
}

// Inferred word view of PATHCELLVIEW and the three track transition words.
// Adapted from Frontline's PATHTRANS. See docs/research/frontline-runtime.md.
typedef struct PATHTRANSITIONVIEW {
    signed int volume : 8;
    unsigned int flags : 8;
    signed int node : 16;
} PATHTRANSITIONVIEW;

// A construction view of PATHTRACKVIEW. The final 32 bytes of name store the short label.
typedef struct PATHTRACKBUILDVIEW {
    unsigned char index;
    signed char control;
    unsigned char paused;
    signed char fadeVolume;
    signed char volume;
    signed char loopcount;
    signed char beat;
    unsigned char unknown07;
    unsigned char queued;
    unsigned char queueindex;
    unsigned short latency;
    short loopnode;
    short event;
    PATHNODEVIEW* current;
    PATHTRANSITIONVIEW play;
    PATHTRANSITIONVIEW restore;
    PATHTRANSITIONVIEW unknown1c;
    int beatlength;
    int length;
    int start;
    int time;
    int xtrack;
    int request;
    char name[128];
    char label[32];
    PATHQUEUEVIEW* queue;
} PATHTRACKBUILDVIEW;

int PATH_createtrackfrombuf(unsigned int handle, int slot, char* name, unsigned int latency,
                                        struct SNDPLAYOPTS* opts, int count, int streamSize, char* buffer,
                                        int size, char* bankData) {
    char* start = buffer;
    int result;

    if (!inited || pfactive || !PATHI_switchproject(0xffffffff))
        return -18;
    PATHI_switchvoice(handle);
    result = -13;
    if (!pfstate->tracks[slot]) {
        PATHTRACKBUILDVIEW* track = (PATHTRACKBUILDVIEW*)buffer;
        PATHTRANSITIONVIEW fade;
        char* p;
        int i;
        signed char c;

        buffer += sizeof(PATHTRACKBUILDVIEW);
        track->queue = (PATHQUEUEVIEW*)buffer;
        buffer += count * sizeof(PATHQUEUEVIEW);
        buffer += 16 - (buffer - start) % 16;
        size -= buffer - start;
        for (i = 0; i < count; i++) {
            track->queue[i].request = -1;
            track->queue[i].node = 0;
            track->queue[i].length = 0;
            track->queue[i].beat = 0;
        }

        fade.volume = -1;
        fade.flags = 0;
        fade.node = -1;
        track->index = slot;
        track->control = pfstate->unknown14;
        track->paused = 0;
        track->fadeVolume = -1;
        track->volume = volscale;
        track->current = 0;
        track->latency = latency;
        track->queued = count;
        track->play = fade;
        track->play.volume = 127;
        track->restore = fade;
        track->unknown1c = fade;
        track->event = -1;
        track->beat = (int)latency < 50 ? 0 : -1;
        track->unknown07 = 0;
        track->loopnode = -1;
        track->loopcount = 0;
        track->start = 0;
        track->beatlength = 0;
        track->length = 0;
        track->time = 0;
        track->request = 0;
        track->queueindex = 0;

        strcpy(track->name, name);
        for (p = name + strlen(name); p >= name && *p != '\\' && *p != '/' && *p != ':'; p--)
            ;
        p++;
        for (i = 0; i < 4; i++) {
            if (((int)handle >> (i + 28)) & 1)
                break;
        }
        sprintf(track->label, "%x%s", i + 1, p);
        c = 'a';
        for (p = track->label + 1; p < track->label + 32; p++) {
            c = (c && *p) ? *p | 0x20 : 0;
            if (!(c >= 'a' && c <= 'z')) {
                c = 0;
                if (p >= track->label + 8) {
                    *p = 0;
                    break;
                }
                *p = ' ';
            }
        }

        pfstate->tracks[slot] = (PATHTRACKVIEW*)track;
        if (PATHI_numtracks(0x0f000000) == 1)
            PATHX_initservice(PATHI_servicetask, PATHI_servicetimer, (void (*)())PATHI_destroyall);
        track->label[8] = 0;
        track->xtrack = PATHX_createtrack(name, track->label, opts, count, streamSize, buffer, size, bankData);
        if (track->xtrack < 0) {
            pfstate->tracks[slot] = 0;
            result = track->xtrack;
        } else {
            track->request = -1;
            result = handle | (1 << slot);
        }
    }
    pfactive = 0;
    pfstate = 0;
    return result;
}

// PATH_overheadtrack sizes a
// track for a number of nodes: PATHX_overheadtrack's size, a 220-byte record
// and 16 bytes per node, then taken up to the next multiple of 16. The function
// name comes from the symbol; the meaning of the sizes is inferred.
int PATH_overheadtrack(int nodes, int streams) {
    int size = PATHX_overheadtrack(nodes, streams) + 220;

    size += nodes * 16;
    size += 16 - size % 16;
    return size;
}

// A track's latency, the tracks' control byte and
// clearing queued events.
int PATH_latency(unsigned int handle, int latency) {
    PATHTRACKVIEW* track = PATHI_gettrackptr(handle);
    if (!track)
        return -8;
    track->latency = latency;
    return 0;
}

int PATH_control(unsigned int handle, unsigned int value) {
    int i;
    int j;
    if (!inited || pfactive || !PATHI_switchproject(-1))
        return -18;
    if (value <= 127) {
        for (i = 0; i < 4; i++) {
            if (pfstates[i].map && (pfstates[i].id & (0xf0000000 & handle)) && (pfstates[i].id & (0x0f000000 & handle))) {
                if (PATHI_switchproject((unsigned char)i)) {
                    for (j = 0; j < 24; j++) {
                        if (pfstate->tracks[j])
                            pfstate->tracks[j]->control = value;
                    }
                }
            }
        }
    }
    pfactive = 0;
    pfstate = 0;
    return 0;
}

void PATH_clearallevents(unsigned int handle) {
    int i;
    int j;
    if (inited && !pfactive && PATHI_switchproject(-1)) {
        for (i = 0; i < 4; i++) {
            if (pfstates[i].map && (pfstates[i].id & (0xf0000000 & handle)) && (pfstates[i].id & (0x0f000000 & handle))) {
                if (PATHI_switchproject((unsigned char)i)) {
                    for (j = 0; j < 16; j++)
                        pfstate->events[j].pending = 0;
                }
            }
        }
        pfactive = 0;
        pfstate = 0;
    }
}

/* Inferred helpers: the bits of a project state's id that name its song and its project. */
static __inline__ unsigned int songof(unsigned int id) { return id & 0x0f000000; }
static __inline__ unsigned int projectof(unsigned int id) { return id & 0xf0000000; }

int PATH_event(unsigned int handle, short id, int flags) {
    PATHEVENTVIEW event;
    unsigned int songbit;
    PATHMAPVIEW* map;
    PATHTRANSITIONVIEW record;
    int pos;
    int forceStart;
    int forceType;
    int i, j, k, index;
    pos = 16;
    forceStart = flags & 0x40;
    forceType = flags & 0x20;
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

// The public jump, destroy, pause, stop, volume and fade
// calls, applied to the tracks a handle selects. The handle's top nibble selects projects,
// the next nibble songs and the low 24 bits tracks.
int PATH_jump(unsigned int handle, int node, signed char type) {
    PATHEVENTVIEW event;
    PATHNODEVIEW* entry;
    int i;
    int j;
    int bit;
    int mask;
    if (!inited || pfactive || !PATHI_switchproject(-1))
        return -18;
    for (i = 0; i < 4; i++) {
        if (pfstates[i].map && (pfstates[i].id & (0xf0000000 & handle)) && (pfstates[i].id & (0x0f000000 & handle))) {
            if (PATHI_switchproject((unsigned char)i)) {
                if (pfstate->leader < 0)
                    type = 1;
                if (node < 0 || node > pfstate->map->nodes)
                    goto done;
                for (j = 0; j < 24; j++) {
                    bit = 1 << j;
                    if (handle & bit) {
                        entry = (PATHNODEVIEW*)((int*)pfstate->map + pfstate->nodemap[node]);
                        if (!entry)
                            goto done;
                        mask = 1 << entry->track;
                        if (mask != bit)
                            goto done;
                        event.node = ~node;
                        event.active = 1;
                        event.type = type;
                        event.bit = mask;
                        event.started = 0;
                        event.value0c = 0;
                        event.value10 = 0;
                        event.pending = ~mask;
                        pfstate->events[0] = event;
                        pfstate->events[1].pending = 0;
                    }
                }
            }
        }
    }
done:
    pfactive = 0;
    pfstate = 0;
    return 0;
}

PATHTRACKVIEW* PATH_destroy(unsigned int handle) {
    PATHTRACKVIEW* track = 0;
    int i;
    int j;
    if (!inited || pfactive || !PATHI_switchproject(-1))
        return 0;
    for (i = 0; i < 4; i++) {
        if (pfstates[i].map && (pfstates[i].id & (0xf0000000 & handle)) && (pfstates[i].id & (0x0f000000 & handle))) {
            if (PATHI_switchproject((unsigned char)i)) {
                for (j = 0; j < 24; j++) {
                    track = pfstate->tracks[j];
                    if (track && ((int)handle >> j & 1)) {
                        int xtrack = track->xtrack;
                        pfstate->tracks[j] = 0;
                        PATHX_destroytrack(xtrack);
                        if (!PATHI_numtracks(0x1000000 << i)) {
                            pfstate->map = 0;
                            PATHI_sortprojects();
                        }
                        goto done;
                    }
                }
            }
        }
    }
done:
    {
        int count = PATHI_numtracks(0x0f000000);
        if (inited && !count)
            PATHX_endservice();
    }
    pfactive = 0;
    pfstate = 0;
    return track;
}

void PATH_pause(unsigned int handle, int pause) {
    int i;
    int j;
    if (inited && !pfactive && PATHI_switchproject(-1)) {
        if (handle == -1)
            paused = pause;
        for (i = 0; i < 4; i++) {
            if (pfstates[i].map && (pfstates[i].id & (0xf0000000 & handle)) && (pfstates[i].id & (0x0f000000 & handle))) {
                if (PATHI_switchproject((unsigned char)i)) {
                    for (j = 0; j < 24; j++) {
                        PATHTRACKVIEW* track = pfstate->tracks[j];
                        if (track && ((int)handle >> j & 1)) {
                            PATHX_pause(track->xtrack, pause);
                            track->paused = pause;
                        }
                    }
                }
            }
        }
        pfactive = 0;
        pfstate = 0;
    }
}

void PATH_stop(unsigned int handle) {
    int i;
    int j;
    if (inited && !pfactive && PATHI_switchproject(-1)) {
        for (i = 0; i < 4; i++) {
            if (pfstates[i].map && (pfstates[i].id & (0xf0000000 & handle)) && (pfstates[i].id & (0x0f000000 & handle))) {
                if (PATHI_switchproject(i)) {
                    for (j = 0; j < 24; j++) {
                        PATHTRACKVIEW* track = pfstate->tracks[j];
                        if (track) {
                            PATHX_stop(track->xtrack);
                            track->node = -1;
                        }
                    }
                }
            }
        }
        pfactive = 0;
        pfstate = 0;
    }
}

void PATH_volume(unsigned int handle, int volume) {
    int i;
    int j;
    if (inited && !pfactive && PATHI_switchproject(-1)) {
        if (volume > 100)
            volume = 100;
        if (volume < 0)
            volume = 0;
        if (handle == -1)
            volscale = volume;
        for (i = 0; i < 4; i++) {
            if (pfstates[i].map && (pfstates[i].id & (0xf0000000 & handle)) && (pfstates[i].id & (0x0f000000 & handle))) {
                if (PATHI_switchproject(i)) {
                    for (j = 0; j < 24; j++) {
                        PATHTRACKVIEW* track = pfstate->tracks[j];
                        if (track && ((int)handle >> j & 1)) {
                            track->volume = volume;
                            PATHX_volume(track->xtrack, track->baseVolume * volume / 100);
                        }
                    }
                }
            }
        }
        pfactive = 0;
        pfstate = 0;
    }
}

void PATH_fade(unsigned int handle, int volume, int time) {
    int i;
    int j;
    if (inited && !pfactive && PATHI_switchproject(-1)) {
        for (i = 0; i < 4; i++) {
            if (pfstates[i].map && (pfstates[i].id & (0xf0000000 & handle)) && (pfstates[i].id & (0x0f000000 & handle))) {
                if (PATHI_switchproject(i)) {
                    for (j = 0; j < 24; j++) {
                        PATHTRACKVIEW* track = pfstate->tracks[j];
                        if (track && ((int)handle >> j & 1)) {
                            PATHX_fade(track->xtrack, volume, time);
                            track->fadeVolume = volume;
                            track->volume = (int)(volume * (100.0f / 127.0f) + 0.5);
                            PATHX_volume(track->xtrack, track->baseVolume * track->volume / 100);
                        }
                    }
                }
            }
        }
        pfactive = 0;
        pfstate = 0;
    }
}
