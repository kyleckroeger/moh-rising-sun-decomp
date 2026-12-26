// A sound that plays from a bank (SoundEntryBank.cpp). AI-assisted reconstruction from GR8E69; see docs/Sound.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "SoundManager.h"
#include "PlacementNew.h"
#include "SoundEvents.h"
#include "SND.h"

SoundEntryBank::SoundEntryBank(const SoundEntryBank &o) : SoundEntry(o), field_d8(o.field_d8), field_dc(o.field_dc) {}

void SoundEntryBank::Clone(SoundEntry *out) const {
    if (out) new(out) SoundEntryBank(*this);
}

// The byte conversion is intentionally after the floating comparisons.
static inline unsigned char ClipVolume(float level) {
    if (!(level > 127.0f)) {
        if (!(level < 0.0f)) return level;
        return 0;
    }
    return 127;
}

int SoundEntryBank::Play() {
    SNDPLAYOPTS opts;
    GetOpts(opts, currentVolume);
    opts.volume = ClipVolume((currentVolume * g_SoundMan.soundVolume) * 127.0f + 0.5f);
    int sound = SNDBANK_play(field_d8, patch, &opts);
    if (sound >= 0) {
        handle = sound;
        if (filterEnabled && emitter) {
            void *filter = emitter->GetFilterDef();
            if (filter) {
                SNDSYS_entercritical();
                SNDCTRL_filteradd(handle, (SNDFILTERDEF *)filter);
                SNDSYS_leavecritical();
            }
        }
        return 0;
    }
    handle = -12;
    return -1;
}

int SoundEntryBank::IsFinished() {
    if (SNDtimeremaining(handle) < 0) {
        Stop();
        handle = -12;
        return 1;
    }
    return 0;
}

void SoundEntryBank::SetFade(float, float, bool) {}

void SoundEntryBank::ResolveSlotNum() {
    if (slotMode > 1) patch = g_SoundMan.slotMap[patch + field_dc];
}

int SoundEntryBank::Stop() {
    SNDSYS_entercritical();
    int result = SNDstop(handle);
    SNDSYS_leavecritical();
    return result < 0 ? -1 : 0;
}

// The two functions below were inline: they follow the class's own inline functions.

// Descriptive clamp helper, not a recovered original name.
static inline int ClipInteger(int x) {
    if (!(x > 127)) {
        if (x >= 0) return x;
        else return 0;
    }
    return 127;
}

inline void SoundEntryBank::SetSndPitch(int pitch) { SNDpitchmult(handle, pitch); }

inline void SoundEntryBank::SetNormSndVol(float volume) {
    int level = (int)((volume * g_SoundMan.soundVolume) * 127.0f + 0.5f);
    int clipped = ClipInteger(level);
    SNDvol(handle, clipped);
}
