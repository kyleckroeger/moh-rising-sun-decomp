// AI-assisted adaptation of kyleckroeger's Frontline snddrv.c (CC0).
// GR8E69 evidence and provenance in docs/research/frontline-mixer.md.
#include "SoundGlobals.h"
#include "SoundDriverWork.h"

namespace Snd {
extern void (*gMutexLockFn)();
extern void (*gMutexUnlockFn)();
}

extern "C" {
extern void (*MIXaudioslicefn)(void**, int);
void OSSleepThread(OSThreadQueue*);
}
extern int everyother;
void SNDPKTPLAYI_flushcallbackdata();
void SNDSYSI_100hzserver();
void SNDSYSI_variabletimerservice();

static inline int roundTick(float curTick) {
    return (int)(!(curTick < 0.0f) ? curTick + 0.5f : curTick - 0.5f);
}

void SNDDRV_thread(void*) {
    static float curTick = 0.1f;
    for (;;) {
        Snd::gMutexLockFn();
        if (sndgs.prehook)
            sndgs.prehook();
        if (snddrv.mixerinited) {
            MIXaudioslicefn(snddrv.mixbuffer, 160);
            SNDPKTPLAYI_flushcallbackdata();
        }
        if (everyother & 1) {
            SNDSYSI_100hzserver();
            curTick += snddrv.tickStep;
            sndgs.ticksnapped = roundTick(curTick);
            if (!(curTick <= 30.0f))
                curTick -= 30.0f;
            SNDSYSI_variabletimerservice();
        }
        if (sndgs.posthook)
            sndgs.posthook();
        Snd::gMutexUnlockFn();
        OSSleepThread(&snddrv.threadqueue);
    }
}
