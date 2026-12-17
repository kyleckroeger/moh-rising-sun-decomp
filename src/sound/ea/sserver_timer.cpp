// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundGlobals.h"

struct SNDTimerView {
    SNDTimerView* next;
    char pad4[4];
    void (*callback)(void*);
    void* data;
};

void SNDSYSI_variabletimerservice() {
    static int lasttick = 0;
    if (sndgs.ticksnapped != lasttick) {
        lasttick = sndgs.ticksnapped;
        for (SNDTimerView* t = sndgs.timers; t; t = t->next)
            t->callback(t->data);
    }
}
