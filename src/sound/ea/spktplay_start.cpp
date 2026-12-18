// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundGlobals.h"
#include "SoundPacket.h"

#if defined(DECOMP_COMPARE)
int SNDPKTPLAYI_gethighchannel(int, int);

struct SNDSAMPLEATTR {
    short detune;
    char pad2;
    signed char volume;
    char pad4;
    signed char send;
    signed char bend;
    char pad7;
    unsigned short flags;
    char pada[2];
    unsigned short pan[6];
    void* data[6];
};

struct SNDPLAYOPTS {
    signed char volume;
    signed char wheel;
    char pad2[2];
    signed char field4;
    signed char level;
    char pad6[2];
    short azimuth;
    char pada[2];
    unsigned short pitch;
    unsigned short time;
    char pad10[2];
    unsigned short field12;
    unsigned short lowpass;
    unsigned short highpass;
};

int SNDI_validrendermode(int*, SNDIPATCHHEADER*);
void SNDPLATFORM_getvoicerange(int, int*, int*);
int SNDVOICEI_alloc(int, int, int*, int, int);
void SNDVOICEI_free(int);
void iSNDcalcpitch(int);
void iSNDcalcvol(int);
void SNDI_calcfxlevel(int, int);
int SNDPLATFORM_packetplay(int, int, int, int, int, int, SNDSAMPLEFORMAT*, SNDSAMPLEATTR*);

extern "C" int SNDPKTPLAY_start(int index, SNDSAMPLEFORMAT* format,
                                SNDSAMPLEATTR* attr, SNDPLAYOPTS* opts) {
    SNDPKTPLAYER* player = sndpps.players[index];
    SNDIPATCHHEADER header;
    int low, high, handle;
    int cursor;
    int channels;
    int mode, i;
    int started = 0;

    header.channels = format->channels;
    channels = header.channels;
    header.modes = attr->flags;
    cursor = 0;
    player->format = *format;
    player->sequence = 0;
    player->frames = 0;
    player->pending = 0;
    player->consumedcount = 0;
    player->releasedcount = 0;
    player->write = 0;
    player->released = 0;
    for (i = 0; i < player->format.channels; ++i) {
        player->readcount[i] = 0;
        player->queued[i] = 0;
        player->read[i] = 0;
        player->buffers[i] = attr->data[i];
    }
    // A successful play exits immediately. On failure try the next compatible mode.
    while (!started && (mode = SNDI_validrendermode(&cursor, &header))) {
        SNDPLATFORM_getvoicerange(mode, &low, &high);
        int voice = SNDVOICEI_alloc(channels, 101, &handle, low, high);
        if (voice < 0) {
            player->handle = -9;
            continue;
        }
        player->handle = handle;
        player->primary = SNDPKTPLAYI_gethighchannel(voice, format->channels);
        SNDVOICEVIEW* v = &sndgs.voices[voice];
        v->baseazimuth = 0;
        v->azimuth = opts->azimuth;
        v->field12 = -1;
        v->detune = attr->detune;
        v->pitchrate = opts->pitch;
        v->ramprate = 0;
        v->volume = opts->volume * 65536;
        v->envelopeleft = 0x7fffffff;
        v->envelope = 127 << 16;
        v->enveloperate = 0;
        v->soundvolume = attr->volume;
        v->wheel = opts->wheel;
        v->segmentcount = 1;
        v->segment = 0;
        v->field5e = 0;
        v->send[0] = attr->send;
        v->field5f = opts->field4;
        v->level[0] = opts->level;
        v->bend = attr->bend * 100;
        v->patch = 0;
        v->last = 0;
        v->segments = 0;
        v->curve = 0;
        v->wheelTable = 0;
        v->keyscale = 0;
        v->lfoTable = 0;
        for (i = 0; i < format->channels; ++i)
            v->azimuths[i] = attr->pan[i];
        v->length = 0;
        v->field18 = -1;
        v->rate = format->rate;
        v->type = format->type;
        v->count = format->channels;
        v->pitch = 0;
        v->flags = mode;
        iSNDcalcpitch(voice);
        iSNDcalcvol(voice);
        SNDI_calcfxlevel(0, voice);
        int result = SNDPLATFORM_packetplay(index, voice, opts->time, opts->field12,
                                            opts->lowpass, opts->highpass, format, attr);
        if (result >= 0)
            break;
        for (i = 0; i < channels; ++i)
            SNDVOICEI_free(sndgs.voices[voice].channels[i]);
        player->handle = result;
    }
    return player->handle;
}
#endif
