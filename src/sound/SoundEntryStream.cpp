// A sound that plays from a stream (SoundEntryStream.cpp). AI-assisted reconstruction from GR8E69. See
// docs/research/sound-controls.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "SoundManager.h"
#include "SND.h"
#include "EACore.h"
#include "PlacementNew.h"

SoundEntryStream::SoundEntryStream() {
    stream = -12;
    requestState = 3;
    remainingMs = 0;
    fileOffset = -1;
    nextHandle = -1;
    field_ec = -1;
}

SoundEntryStream::SoundEntryStream(const SoundEntryStream &o)
    : SoundEntry(o), stream(o.stream), requestState(o.requestState),
      remainingMs(o.remainingMs), fileOffset(o.fileOffset), nextHandle(o.nextHandle) {}

void SoundEntryStream::Clone(SoundEntry *out) const {
    if (out) new(out) SoundEntryStream(*this);
}

int SoundEntryStream::Play() {
    int available = g_SoundMan.GetFreeStream();
    if (available < 0) return -1;

    int offset, size;
    BIG_locateentryz(g_SoundMan.levelStreamHeader, 0, patch, &offset, &size);
    nextHandle = available;
    stream = available;
    SNDSYS_leavecritical();
    handle = SNDSTRM_queuefile(stream, 0, g_SoundMan.GetStreamName(), offset);
    SNDSYS_entercritical();
    fileOffset = offset;
    SetNormSndVol(volume);
    SetSndPitch(pitch);
    if (looping) ++patch;
    return 0;
}

void SoundEntryStream::SetSndPitch(int value) { SNDSTRM_pitchmult(stream, value); }

void SoundEntryStream::UpdatePlayStatus() {
    SNDSTREAMSTATUS status;
    SNDSTREAMREQUESTSTATUS request;
    SNDSTRM_status(stream, &status);
    SNDSTRM_requeststatus(status.request, &request);
    requestState = request.state;
    remainingMs = request.remaining;
    if (looping && status.requests == 1) {
        int size;
        BIG_locateentryz(g_SoundMan.levelStreamHeader, 0, patch, &fileOffset, &size);
        SNDSYS_leavecritical();
        nextHandle = SNDSTRM_queuefile(stream, 0, g_SoundMan.GetStreamName(), fileOffset);
        SNDSYS_entercritical();
    }
    if (handle != nextHandle) handle = nextHandle;
}

int SoundEntryStream::IsFinished() { return requestState == 3; }

void SoundEntryStream::SetFade(float start, float end, bool stop) {
    fading = 1;
    fadeTarget = end;
    fadeStart = start;
    SetVolume(start);
    stopAfterFade = stop;
    if (stopAfterFade)
        field_cc = (fadeTarget - fadeStart) / fadeOutSteps;
    else
        field_cc = (fadeTarget - fadeStart) / fadeInSteps;
}

int SoundEntryStream::CheckFade() {
    if (fading == 1 && handle >= 0) {
        volume += field_cc;
        updates |= 1;
        if (!(field_cc <= 0.0f)) {
            if (!(volume < fadeTarget)) {
                fading = 0;
                volume = fadeTarget;
                fadeTarget = -1.0f;
            }
        } else if (!(volume > fadeTarget)) {
            fading = 0;
            volume = fadeTarget;
            updates |= 1;
            fadeTarget = -1.0f;
        }
    }
    if (stopAfterFade && !fading) {
        SNDstop(handle);
        SNDSTRM_purge(stream);
        field_4c = 1;
        stopAfterFade = 0;
        SetVolume(fadeTarget);
        fadeTarget = -1.0f;
        return 1;
    }
    return 0;
}

void SoundEntryStream::SetUnPauseVolumes(float gain) {
    if (fading) {
        SetVolume(fadeTarget * gain);
        SetPitch(pitch);
        fading = 0;
        if (stopAfterFade) {
            SNDstop(handle);
            SNDSTRM_purge(stream);
            stopAfterFade = 0;
            field_4c = 1;
        }
        fadeTarget = -1.0f;
    } else {
        SetVolume(volumeLimit * gain);
        SetPitch(pitch);
    }
    fading = 0;
}

int SoundEntryStream::Stop() {
    SNDSYS_entercritical();
    int result = SNDstop(handle);
    SNDSTRM_purge(stream);
    field_4c = 1;
    stopAfterFade = 0;
    SetVolume(0.0f);
    fadeTarget = -1.0f;
    SNDSYS_leavecritical();
    return result < 0 ? -1 : 0;
}

// It was inline: it follows the class's own inline functions.
inline void SoundEntryStream::SetNormSndVol(float gain) {
    int level = (int)((gain * g_SoundMan.soundVolume) * 127.0f + 0.5f);
    int clipped;
    if (!(level > 127)) {
        if (level >= 0) clipped = level;
        else clipped = 0;
    } else clipped = 127;
    SNDSTRM_vol(stream, clipped);
}
