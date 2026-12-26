// A sound to play or playing (SoundEntry.cpp): its settings from a table row, its position and its volume. AI-assisted
// reconstruction from GR8E69; see docs/Sound.md and docs/research/audio-exact.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "SoundManager.h"
#include "SoundEvents.h"
#include "SND.h"
#include <string.h>

long long MathFunRandomI64(long long, long long);

SoundEntry::SoundEntry() {
    field_00 = 0;
    field_02 = 0;
    field_04 = 0;
    spatial = 0;
    looping = 0;
    field_10 = 0;
    field_14 = 4096;
    field_16 = 4096;
    pitch = 4096;
    volume = 0.0f;
    volumeLimit = 0.0f;
    attenuation = 0.0f;
    delay = 0.0f;
    field_4c = 0;
    emitter = 0;
    distance = 0.0f;
    azimuth = 0;
    eventID = -12;
    bussStep = 0.0f;
    bussStepReady = 0;
    field_84 = 0;
    field_88 = 0;
    subtitleCRC = 0;
    updates = 0;
    handle = -12;
    patch = 0;
    bankMask = 0;
    fadeTarget = -1.0f;
    fadeStart = -1.0f;
    stopAfterFade = 0;
    fading = 0;
    fadeInSteps = 70;
    fadeOutSteps = 70;
    currentVolume = 0.0f;
    slotMode = 0;
    field_cc = 0.0f;
    filterEnabled = 0;
    memset(bussCRCs, 0, sizeof(bussCRCs));
    int *parameter = params;
    for (int i = 3; i > 0; --i)
        *parameter++ = 0;
    callbackDelta = 0.0f;
    SetEmitter(0);
}

SoundEntry::~SoundEntry() {
    if (emitter) {
        emitter->~SoundEmitter();
        emitter = 0;
    }
}

void SoundEntry::copyData(const SoundEntry &source) {
    fadeInSteps = source.fadeInSteps;
    fadeOutSteps = source.fadeOutSteps;
    fading = source.fading;
    field_00 = source.field_00;
    field_02 = source.field_02;
    field_04 = source.field_04;
    spatial = source.spatial;
    looping = source.looping;
    field_10 = source.field_10;
    slotMode = source.slotMode;
    field_14 = source.field_14;
    field_16 = source.field_16;
    pitch = source.pitch;
    volume = source.volume;
    volumeLimit = source.volumeLimit;
    fadeTarget = source.fadeTarget;
    fadeStart = source.fadeStart;
    stopAfterFade = source.stopAfterFade;
    attenuation = source.attenuation;
    delay = source.delay;
    field_4c = source.field_4c;
    SetEmitter(source.emitter);
    distance = source.distance;
    azimuth = source.azimuth;
    eventID = source.eventID;
    bussStep = source.bussStep;
    bussStepReady = source.bussStepReady;
    field_84 = source.field_84;
    field_88 = source.field_88;
    for (int i = 0; i < 3; ++i)
        params[i] = source.params[i];
    callbackDelta = source.callbackDelta;
    updates = source.updates;
    subtitleCRC = source.subtitleCRC;
    handle = source.handle;
    patch = source.patch;
    bankMask = source.bankMask;
    currentVolume = source.currentVolume;
    field_cc = source.field_cc;
    filterEnabled = source.filterEnabled;
    memcpy(bussCRCs, source.bussCRCs, sizeof(bussCRCs));
}

SoundEntry::SoundEntry(const SoundEntry &other) { copyData(other); }

int SoundEntry::SetSoundEntry(unsigned char *row, ColumnMap *columns, int count) {
    int byteValue = 0, shortValue = 0, wordValue = 0, mask = 0;
    float realValue = 0.0f;
    unsigned char buss = 0;
    int volumeMin = -1, volumeMax = -1;
    int delayMin = -1, delayMax = -1;
    int pitchMax = -1, pitchMin = -1;
    for (int i = 0; i < count; ++i) {
        unsigned char *field = row + columns[i].offset;
        switch ((unsigned int)columns[i].type) {
        case 0:
        case 1: byteValue = *(signed char *)field; break;
        case 2: shortValue = *(short *)field; break;
        case 3:
        case 6:
        case 7: wordValue = *(int *)field; break;
        case 5: realValue = *(float *)field;
            // Fall through to read the raw bits as well.
        case 4: mask = *(int *)field; break;
        }
        switch (columns[i].nameCRC) {
        case 0xbc1069ff: patch = shortValue; break;
        case 0x55c19453: slotMode = byteValue; break;
        case 0x20ad4490: subtitleCRC = wordValue; break;
        case 0x7fff5f24: bankMask = mask; break;
        case 0xceae16cb: field_00 = shortValue; break;
        case 0xdc4d3849: field_02 = byteValue; break;
        case 0xf33d5c14: field_04 = byteValue ? 1 : 0; break;
        case 0x9f89304e: spatial = byteValue ? 1 : 0; break;
        case 0x016db2d0: looping = byteValue ? 1 : 0; break;
        case 0xbaf43b83: field_10 = byteValue ? 1 : 0; break;
        case 0xa2bf7614:
            pitchMin = field_14 = shortValue;
            if (pitchMax != -1)
                pitch = MathFunRandomI64(pitchMin, pitchMax);
            break;
        case 0x9eb2494d:
            pitchMax = field_16 = shortValue;
            if (pitchMin != -1)
                pitch = MathFunRandomI64(pitchMin, pitchMax);
            break;
        case 0xceb353d1:
            volumeMin = byteValue;
            if (volumeMax != -1)
                volume = volumeLimit = (int)MathFunRandomI64(volumeMin, volumeMax) * 0.01f;
            break;
        case 0xf2be6c88:
            volumeMax = byteValue;
            if (volumeMin != -1)
                volume = volumeLimit = (int)MathFunRandomI64(volumeMin, volumeMax) * 0.01f;
            break;
        case 0x80d01564: attenuation = realValue; break;
        case 0x4045bdb6:
            delayMin = shortValue;
            if (delayMax != -1)
                delay = MathFunRandomI64(delayMin, delayMax);
            break;
        case 0x7c4882ef:
            delayMax = shortValue;
            if (delayMin != -1)
                delay = MathFunRandomI64(delayMin, delayMax);
            break;
        case 0xbd78c7a3:
            if (shortValue) fadeInSteps = shortValue;
            break;
        case 0x67b36715:
            if (shortValue) fadeOutSteps = shortValue;
            break;
        case 0x986307c7:
        case 0xc6d01e9f:
        case 0xb1d72e09:
            bussCRCs[buss++] = wordValue;
            break;
        }
    }
    return 1;
}

void SoundEntry::SetEmitter(const SoundEmitter *p) {
    if (p) {
        emitter = (SoundEmitter *)emitterStorage;
        p->Clone(emitter);
    } else emitter = 0;
}

// Descriptive helper; the original inline name is unknown.
static inline int ShouldNotify(const SoundEntry &entry, SoundCBEventCode code) {
    if (entry.field_84) return (code & entry.field_88) != 0;
    return 0;
}

void SoundEntry::DoNotifyCallback(SoundCBEventCode code) {
    if (ShouldNotify(*this, code))
        ((void (*)(SoundEntry *, SoundCBEventCode))field_84)(this, code);
}

// Descriptive helper; the unordered lower-bound path produces zero.
static inline unsigned char ConvertVolume(float v) {
    float level = v * 127.0f + 0.5f;
    if (!(level > 127.0f)) {
        if (!(level >= 0.0f)) level = 0.0f;
        return level;
    }
    return 127;
}

void SoundEntry::GetOpts(SNDPLAYOPTS &opts, float &v) {
    SNDplaysetdef(&opts);
    if (field_04 == 1) {
        v = CalculateVolDistance();
        opts.azimuth = azimuth;
    } else v = volume;
    opts.volume = ConvertVolume(v);
    opts.pitchMult = pitch;
}

void SoundEntry::Calculate3D() {
    int oldAzimuth = azimuth;
    float oldDistance = distance;
    if (emitter) {
        if (emitter->GetObjRef() == 0 && emitter->GetType() == 0) {
            if (looping) field_4c = 1;
        } else {
            azimuth = emitter->GetAzimuth();
            distance = emitter->GetDistance();
        }
        if (oldDistance != distance) updates |= 2;
        if (oldAzimuth != azimuth) updates |= 4;
    }
}

int SoundEntry::UpDateSoundParams() {
    int result = 0;
    if (updates & 4) result = SND3dpos(handle, azimuth, 0);
    if ((updates & 2) || (updates & 1)) {
        if (spatial) currentVolume = CalculateVolDistance();
        else currentVolume = volume;
        SetNormSndVol(currentVolume);
    }
    if (updates & 8) SetSndPitch(pitch);
    updates = 0;
    return result;
}

float SoundEntry::CalculateVolDistance() {
    float slope = volumeLimit * (attenuation * (1.0f / 30.0f));
    float v;
    if (!(distance <= 0.0f))
        v = volumeLimit - slope * distance;
    else
        v = volume;
    if (!(v < volumeLimit))
        v = volumeLimit;
    return v;
}
