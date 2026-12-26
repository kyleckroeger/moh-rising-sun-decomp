// Playing a bank's patches (stagpat.c). SNDBANKI_playpatch takes a free patch key, parses the patch's timbres and starts
// every timbre whose volume and key ranges cover the play options, with one random detune for the whole patch. It then
// drops voices already over and tags the rest with the key, marking the last one; a lone voice needs no key. If a timbre
// fails or nothing is left, the started voices are stopped.
// AI-assisted reconstruction from GR8E69. Adapted from the Frontline decompilation's src/ea/stagpat.c (CC0); see
// docs/Sound.md and docs/research/frontline-audio.md.
#include "SNDGlobals.h"
#include "SNDTypes.h"
#include "SNDBank.h"

int SNDBANKI_findfreekey() {
    static unsigned char freekey = 0;
retry:
    if (!++freekey)
        ++freekey;
    for (int i = 0; i < sndgs.voiceCount; ++i) {
        SNDVOICEVIEW* voice = &sndgs.voices[i];
        if (voice->state && voice->patchKey == freekey)
            goto retry;
    }
    return freekey;
}

int SNDI_validrendermode(int*, SNDIPATCHHEADER*);
void SNDPLATFORM_getvoicerange(int, int*, int*);
int SNDVOICEI_alloc(int, int, int*, int, int);
int randrange(int);
unsigned short SNDI_pantoazimuth(int);
int iSNDrandom();
void iSNDcalcpitch(int);
void SNDI_calcfxlevel(int, int);
void iSNDcalcvol(int);
int SNDPLATFORM_playtimbre(SNDIPATCHHEADER*, void*, int, int, int, int, int);
void SNDVOICEI_free(int);

int SNDBANKI_playtimbre(int bank, int patch, void* data, SNDPLAYOPTS* options, SNDIPATCHHEADER* header, int key,
                        int volume, int detune) {
    int iter;
    int low;
    int high;
    int result;
    int mode;
    int start;
    SNDVOICEVIEW* v;
    int voice;
    int pitchWheel;
    int fxLevel;
    int pan;
    int level;
    int played;
    int i;
    result = -9;
    start = (signed char)options->volume;
    pitchWheel = (signed char)options->pitchWheel;
    fxLevel = (signed char)options->fxLevel;
    // GR8E69 still tests this zero flag after a failed start. A successful
    // mode exits directly, before the loop condition runs again.
    played = 0;
    iter = 0;
    while (!played) {
        mode = SNDI_validrendermode(&iter, header);
        if (!mode)
            break;
        SNDPLATFORM_getvoicerange(mode, &low, &high);
        voice = SNDVOICEI_alloc(header->channels, header->priority, &result, low, high);
        if (voice >= 0) {
            v = &sndgs.voices[voice];
            pan = header->pan;
            if (header->panRandom) {
                pan += randrange(header->panRandom);
                if (pan < 0)
                    pan = 0;
                else if (pan > 127)
                    pan = 127;
            }
            v->baseAzimuth = SNDI_pantoazimuth(pan);
            v->detune = header->detune;
            v->detune -= (header->rootKey - key) * 100;
            if (detune)
                v->detune += detune;
            if (header->detuneRandom)
                v->detune += randrange(header->detuneRandom);
            v->volumeCurve = header->volumeCurve;
            v->wheelCurve = header->wheelCurve;
            v->fadeRate = 0;
            v->volume = start << 16;
            level = header->volume;
            if (header->volumeRandom)
                level += randrange(header->volumeRandom);
            if (level > 127)
                level = 127;
            if (level < 0)
                level = 0;
            v->soundVolume = level * volume / 127;
            v->wheelRange = header->wheelRange * 100;
            v->pitchWheel = pitchWheel;
            v->envelope = header->envelope;
            v->envLevel = header->envelopeLevel << 16;
            v->envStage = 0;
            v->envStages = header->envStages;
            v->unknown5e = header->unknown0e;
            v->envTime = v->envelope[0];
            if (v->envTime < 0)
                v->envTime = 0x7fffffff;
            v->envRate = ((v->envelope[1] << 16) - v->envLevel) / v->envTime;
            // The existing voice view calls the volume LFO table and
            // phase keyscale and key. iSNDcalcvol consumes this pair.
            v->volLfo = header->volLfo;
            v->pitchLfo = header->pitchLfo;
            v->volLfoLength = header->volLfoLength;
            v->pitchLfoLength = header->pitchLfoLength;
            v->pitchLfoDepth = header->pitchLfoDepth;
            if (header->volLfoRandom)
                v->volLfoPhase = (unsigned int)iSNDrandom() % header->volLfoRandom;
            else
                v->volLfoPhase = 0;
            if (header->pitchLfoRandom)
                v->pitchLfoPhase = (unsigned int)iSNDrandom() % header->pitchLfoLength;
            else
                v->pitchLfoPhase = 0;
            v->timeMult = (unsigned short)options->timeMult;
            v->pitchMult = options->pitchMult;
            v->pitch = 0;
            iSNDcalcpitch(voice);
            v->bank = bank;
            v->patch = patch;
            v->azimuth = v->baseAzimuth + options->azimuth;
            v->elevation = options->elevation;
            v->loopEnd = header->loopEnd;
            v->length = header->length;
            v->rate = header->rate;
            v->type = header->type;
            v->channelCount = header->channels;
            v->rendermode = mode;
            for (i = 0; i < header->channels; i++)
                v->azimuths[i] = header->azimuths[i];
            v->dryLevel = options->dryLevel;
            v->fxSend[0] = header->fxSend;
            v->fxLevel[0] = fxLevel;
            SNDI_calcfxlevel(0, voice);
            iSNDcalcvol(voice);
            if (SNDPLATFORM_playtimbre(header, data, voice, (unsigned short)options->timeMult,
                                      (unsigned short)options->unknown12, options->lowpass,
                                      (unsigned short)options->highpass) < 0) {
                for (i = 0; i < header->channels; i++)
                    SNDVOICEI_free(sndgs.voices[voice].channels[i]);
                result = -9;
            } else
                break;
        }
    }
    return result;
}

struct TAGGEDPATCH;
extern "C" int SNDover(int);
extern "C" int SNDstop(int);
int SNDVOICEI_get(int);
int SNDI_parsetimbre(void**, SNDIPATCHHEADER*);
void SNDBANKI_userdatacallback(SNDIPATCHHEADER*, int);

int SNDBANKI_playpatch(void* data, TAGGEDPATCH* patch, int bank, int index, SNDPLAYOPTS* opts) {
    SNDVOICEVIEW* voice = 0;
    int count = 0;
    int randomized = 0;
    int detune = 0;
    int result = -9;
    int i;
    int more;
    int total;
    SNDIPATCHHEADER header;
    int handles[12];
    if (!patch)
        return -8;
    if (!data)
        data = patch;
    int key = opts->key;
    int volume = opts->velocity;
    patch = (TAGGEDPATCH*)((char*)patch + 4);
    int patchKey = SNDBANKI_findfreekey();
    do {
        more = SNDI_parsetimbre((void**)&patch, &header);
        if (!randomized) {
            if (header.detuneRange)
                detune = randrange(header.detuneRange);
            randomized = 1;
        }
        if (volume >= header.lowVelocity && volume <= header.highVelocity && key >= header.lowKey && key <= header.highKey) {
            result = SNDBANKI_playtimbre(bank, index, data, opts, &header, key, volume, detune);
            if (result < 0)
                goto fail;
            handles[count++] = result;
            SNDBANKI_userdatacallback(&header, 1);
        }
    } while (more);
    total = count;
    count = 0;
    for (i = 0; i < total; i++) {
        if (!SNDover(handles[i]))
            handles[count++] = handles[i];
    }
    if (!count)
        goto fail;
    if (count == 1) {
        int v = SNDVOICEI_get(handles[0]);
        if (v >= 0) {
            voice = &sndgs.voices[v];
            voice->patchKey = 0;
            voice->lastOfPatch = 0;
        }
    } else {
        for (i = 0; i < count; i++) {
            int v = SNDVOICEI_get(handles[i]);
            if (v >= 0) {
                voice = &sndgs.voices[v];
                voice->patchKey = patchKey;
                voice->lastOfPatch = 0;
            }
        }
        voice->lastOfPatch = 1;
    }
    return result;
fail:
    for (i = 0; i < count;)
        SNDstop(handles[i++]);
    return result;
}
