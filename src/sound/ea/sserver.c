// The sound library's periodic service (sserver.c), its critical sections and the default mutex hooks.
// SNDSYSI_100hzserver advances the tick, runs the driver's service pass and the registered clients, then walks the
// playing voices: it steps the pitch and volume modulation counters, the volume ramp (a ramp's end stops or clamps) and
// the volume envelope, whose segments are 8-byte (duration, level) records.
// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SNDGlobals.h"

void SNDSYSI_variabletimerservice() {
    static int lasttick = 0;
    if (sndgs.ticksnapped != lasttick) {
        lasttick = sndgs.ticksnapped;
        for (SNDTIMER* t = sndgs.timers; t; t = t->next)
            t->callback(t->data);
    }
}

void iSNDserve();
void iSNDcalcpitch(int);
void iSNDcalcvol(int);
int SNDPLATFORM_setpitch(int);
void SNDPLATFORM_setvol(int);
extern "C" void SNDstop(int);

void SNDSYSI_100hzserver() {
    int i;

    sndgs.ticks++;
    iSNDserve();
    for (i = 0; i < sndgs.hzclients; i++)
        sndgs.hzclient[i]();
    for (i = 0; i < sndgs.voiceCount; i++) {
        SNDVOICEVIEW* voices = (SNDVOICEVIEW*)sndgs.voices;
        SNDVOICEVIEW* voice = &voices[i];

        if (voice->state == 1 && voices[i].handle >= 0) {
            int changed;

            if (voice->pitchLfo) {
                if (++voice->pitchLfoPhase >= voice->pitchLfoLength)
                    voice->pitchLfoPhase = 0;
                voice->pitch = 0;
                iSNDcalcpitch(i);
                SNDPLATFORM_setpitch(i);
            }
            changed = 0;
            if (voice->volLfo) {
                changed = 1;
                if (++voice->volLfoPhase >= voice->volLfoLength)
                    voice->volLfoPhase = 0;
            }
            if (voice->fadeRate) {
                changed = 1;
                voice->volume += voice->fadeRate;
                if (voice->fadeRate < 0) {
                    int target = voice->fadeTarget;
                    if (voice->volume > target) goto ramped;
                    voice->volume = target;
                    voice->fadeRate = 0;
                } else {
                    int target = voice->fadeTarget;
                    if (voice->volume < target) goto ramped;
                    voice->volume = target;
                    voice->fadeRate = 0;
                }
                ramped:;
                if (voice->volume < 0) {
                    SNDstop(voice->handle);
                    continue;
                }
            }
            voice->envTime--;
            if (voice->envRate) {
                changed = 1;
                voice->envLevel += voice->envRate;
            }
            if (voice->envTime == 0) {
                if (++voice->envStage >= voice->envStages) {
                    SNDstop(voice->handle);
                    continue;
                }
                int* segment = voice->envelope + voice->envStage * 2;
                int duration = segment[0];
                voice->envTime = duration;
                if (duration < 0)
                    voice->envTime = 0x7FFFFFFF;
                voice->envRate = ((segment[1] << 16) - voice->envLevel) / voice->envTime;
            }
            if (changed) {
                iSNDcalcvol(i);
                if (voice->handle >= 0)
                    SNDPLATFORM_setvol(i);
            }
        }
    }
}

void SNDI_mutexlock();
void SNDI_mutexunlock();

namespace Snd {
void DefaultMutexLockFn() {
    SNDI_mutexlock();
}

void DefaultMutexUnlockFn() {
    SNDI_mutexunlock();
}
}

namespace Snd {
void (*gMutexLockFn)(void) = DefaultMutexLockFn;
void (*gMutexUnlockFn)(void) = DefaultMutexUnlockFn;
}

extern "C" void SNDSYS_entercritical(void) {
    Snd::gMutexLockFn();
    sndgs.critical++;
}

extern "C" void SNDSYS_leavecritical(void) {
    sndgs.critical--;
    Snd::gMutexUnlockFn();
}
