// Adapted from kyleckroeger/moh-frontline-decomp (CC0). See docs/research/frontline-runtime.md.
#ifdef DECOMP_COMPARE
#include "PathTrack.h"

// Inferred word view of PATHCELLVIEW and the three track transition words.
// Adapted from Frontline's PATHTRANS. See docs/research/frontline-runtime.md.
struct PATHTRANSITIONVIEW {
    signed int volume : 8;
    unsigned int flags : 8;
    signed int node : 16;
};

// A construction view of PATHTRACKVIEW. The final 32 bytes of name store the short label.
struct PATHTRACKBUILDVIEW {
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
};

static inline char* pathBaseName(char* name) {
    char* p;
    for (p = name + strlen(name); p >= name && *p != '\\' && *p != '/' && *p != ':'; p--)
        ;
    return p + 1;
}

static inline int projectIndex(int id) {
    int i;
    for (i = 0; i < 4; i++) {
        if ((id >> (i + 28)) & 1)
            break;
    }
    return i;
}

extern "C" int PATH_createtrackfrombuf(unsigned int handle, int slot, char* name, unsigned int latency,
                                        SNDPLAYOPTS* opts, int count, int streamSize, char* buffer,
                                        int size, char* bankData) {
    char* start = buffer;
    int result;

    if (!inited || pfactive || !PATHI_switchproject(0xffffffff))
        return -18;
    PATHI_switchvoice(handle);
    result = -13;
    if (!pfstate->tracks[slot]) {
        PATHTRACKBUILDVIEW* track = (PATHTRACKBUILDVIEW*)buffer;
        buffer += sizeof(PATHTRACKBUILDVIEW);
        track->queue = (PATHQUEUEVIEW*)buffer;
        buffer += count * sizeof(PATHQUEUEVIEW);
        buffer += 16 - (buffer - start) % 16;
        size -= buffer - start;
        for (int i = 0; i < count; i++) {
            track->queue[i].request = -1;
            track->queue[i].node = 0;
            track->queue[i].length = 0;
            track->queue[i].beat = 0;
        }

        PATHTRANSITIONVIEW fade;
        fade.volume = -1;
        fade.flags = 0;
        fade.node = -1;
        track->index = slot;
        track->control = pfstate->unknown14;
        track->paused = 0;
        track->volume = volscale;
        track->fadeVolume = -1;
        track->current = 0;
        track->latency = latency;
        track->queued = count;
        track->play = fade;
        track->play.volume = 127;
        track->restore = fade;
        track->unknown1c = fade;
        track->event = -1;
        track->beat = (int)latency < 50 ? 0 : -1;
        track->loopcount = 0;
        track->loopnode = -1;
        track->unknown07 = 0;
        track->start = 0;
        track->beatlength = 0;
        track->length = 0;
        track->time = 0;
        track->request = 0;
        track->queueindex = 0;

        strcpy(track->name, name);
        char* base = pathBaseName(name);
        int project = projectIndex(handle);
        sprintf(track->label, "%x%s", project + 1, base);
        signed char c = 'a';
        for (char* q = track->label + 1; q < track->label + 32; q++) {
            c = (c && *q) ? *q | 0x20 : 0;
            if (!(c >= 'a' && c <= 'z')) {
                c = 0;
                if (q >= track->label + 8) {
                    *q = 0;
                    break;
                }
                *q = ' ';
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
#endif
