// Codex-assisted adaptation from Frontline src/game/static_obj.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#if defined(DECOMP_COMPARE)
#include "SceneObjects.h"

static inline int ReversePlayback(const CStaticObject &o) { return o.flags.playReverse; }

// PlayAnimation seeds motionStart. AnimUpdate advances this word at +0x24c.
void CStaticObject::AnimUpdate(float dt) {
    if (motionFrameCount && motionSpeed) {
        motionElapsed += dt;
        if (!(motionElapsed < (float)motionSpeed)) {
            float interval = motionSpeed;
            do {
                motionElapsed -= interval;
                if (flags.playReverse)
                    motionStart--;
                else
                    motionStart++;
            } while (motionElapsed >= interval);
        }
        if (motionEnd) {
            if (motionStart >= motionEnd && ReversePlayback(*this) == 0) {
                if (motionEvent != -1) {
                    TriggerScriptEvent(motionEvent, 0, false);
                    motionEvent = -1;
                }
                motionStart = motionEnd - 1;
                motionSpeed = 0;
            } else if (motionStart <= motionEnd && flags.playReverse) {
                if (motionEvent != -1) {
                    TriggerScriptEvent(motionEvent, 0, false);
                    motionEvent = -1;
                }
                motionStart = motionEnd;
                motionSpeed = 0;
            }
        } else if (flags.playReverse) {
            while (motionStart < 0)
                motionStart += motionFrameCount;
        } else {
            while (motionStart >= motionFrameCount)
                motionStart -= motionFrameCount;
        }
    }
}
#endif
