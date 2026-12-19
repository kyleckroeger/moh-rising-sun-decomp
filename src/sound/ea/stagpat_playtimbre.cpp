// Adapted from Frontline src/ea/stagpat.c (CC0) with Codex. See docs/research/frontline-audio.md.
#include "SoundGlobals.h"
#include "SoundPlayOptions.h"
#include "SoundTimbre.h"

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
    start = (signed char)options->byte0;
    pitchWheel = (signed char)options->byte1;
    fxLevel = (signed char)options->byte5;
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
            v->baseazimuth = SNDI_pantoazimuth(pan);
            v->detune = header->detune;
            v->detune -= (header->rootKey - key) * 100;
            if (detune)
                v->detune += detune;
            if (header->detuneRandom)
                v->detune += randrange(header->detuneRandom);
            v->curve = header->volumeCurve;
            v->wheelTable = header->wheelCurve;
            v->ramprate = 0;
            v->volume = start << 16;
            level = header->volume;
            if (header->volumeRandom)
                level += randrange(header->volumeRandom);
            if (level > 127)
                level = 127;
            if (level < 0)
                level = 0;
            v->soundvolume = level * volume / 127;
            v->bend = header->wheelRange * 100;
            v->wheel = pitchWheel;
            v->segments = header->envelope;
            v->envelope = header->envelopeLevel << 16;
            v->segment = 0;
            v->segmentcount = header->envStages;
            v->field5e = header->unknown0e;
            v->envelopeleft = v->segments[0];
            if (v->envelopeleft < 0)
                v->envelopeleft = 0x7fffffff;
            v->enveloperate = ((v->segments[1] << 16) - v->envelope) / v->envelopeleft;
            // The existing voice view calls the volume LFO table and
            // phase keyscale and key. iSNDcalcvol consumes this pair.
            v->keyscale = header->volLfo;
            v->lfoTable = header->pitchLfo;
            v->volLfoLength = header->volLfoLength;
            v->pitchLfoLength = header->pitchLfoLength;
            v->lfoDepth = header->pitchLfoDepth;
            if (header->volLfoRandom)
                v->key = (unsigned int)iSNDrandom() % header->volLfoRandom;
            else
                v->key = 0;
            if (header->pitchLfoRandom)
                v->lfo = (unsigned int)iSNDrandom() % header->pitchLfoLength;
            else
                v->lfo = 0;
            v->timeMult = (unsigned short)options->shortE;
            v->pitchrate = options->shortC;
            v->pitch = 0;
            iSNDcalcpitch(voice);
            v->field12 = bank;
            v->patchIndex = patch;
            v->azimuth = v->baseazimuth + options->short8;
            v->distance = options->shortA;
            v->field18 = header->loopEnd;
            v->length = header->length;
            v->rate = header->rate;
            v->type = header->type;
            v->count = header->channels;
            v->flags = mode;
            for (i = 0; i < header->channels; i++)
                v->azimuths[i] = header->azimuths[i];
            v->field5f = options->byte4;
            v->send[0] = header->fxSend;
            v->level[0] = fxLevel;
            SNDI_calcfxlevel(0, voice);
            iSNDcalcvol(voice);
            if (SNDPLATFORM_playtimbre(header, data, voice, (unsigned short)options->shortE,
                                      (unsigned short)options->short12, options->short14,
                                      (unsigned short)options->short16) < 0) {
                for (i = 0; i < header->channels; i++)
                    SNDVOICEI_free(sndgs.voices[voice].channels[i]);
                result = -9;
            } else
                break;
        }
    }
    return result;
}
