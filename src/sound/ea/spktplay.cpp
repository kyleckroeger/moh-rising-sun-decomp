// The packet player (spktplay.c): a voice fed from packets that the caller submits. SNDPKTPLAY_submit copies a packet
// into the next free slot with a sequence number and counts its channels' data as queued; SNDPKTPLAYI_get hands the
// driver a channel's next packet, the primary channel also releasing the oldest delivered packet and moving its frames
// from queued to pending; the frames-done and release callbacks are deferred to SNDPKTPLAYI_flushcallbackdata.
// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SNDPacketPlayer.h"
#include "SNDGlobals.h"
#include "SNDBank.h"

extern "C" {
SNDPPSVIEW sndpps;
}

extern "C" void SNDSYS_entercritical();
extern "C" void SNDSYS_leavecritical();
int SNDPLATFORM_packetoverhead(void);
int SNDPLATFORM_packetplaycreate(int, void*);

int SNDPKTPLAYI_gethighchannel(int voice, int count) {
    int highest = -1;
    int result = -1;
    for (int i = 0; i < count; ++i) {
        int channel = sndgs.voices[voice].channels[i];
        if (channel > highest) {
            highest = channel;
            result = i;
        }
    }
    return result;
}

int SNDPKTPLAYI_overhead(int packets) {
    return packets * 32 + 156;
}

extern "C" int SNDPKTPLAY_overhead(int packets) {
    int size = SNDPKTPLAYI_overhead(packets);

    return size + SNDPLATFORM_packetoverhead();
}

extern "C" int SNDPKTPLAY_create(void (*release)(void*, void*),
                                 void (*framesdone)(int, int, void*), void* data,
                                 void* memory, unsigned int size) {
    int i;
    SNDSYS_entercritical();
    i = 0;
    if (i < sndgs.opts.packetPlayers) {
        SNDPKTPLAYER** table = sndpps.players;
        for (; i < sndgs.opts.packetPlayers; ++i) {
            SNDPKTPLAYER** slot = (SNDPKTPLAYER**)((char*)table + (i << 2));
            if (!*slot)
                goto found;
        }
    }
    SNDSYS_leavecritical();
    return -9;

found:
    if (SNDPLATFORM_packetplaycreate(i, memory) < 0) {
        SNDSYS_leavecritical();
        return -6;
    }
    void* base = memory;
    memory = (char*)memory + SNDPLATFORM_packetoverhead();
    size -= SNDPLATFORM_packetoverhead();
    SNDPKTPLAYER* player = (SNDPKTPLAYER*)memory;
    player->maxpackets = (size - 156) / 32;
    player->memory = base;
    player->release = release;
    player->framesdone = framesdone;
    player->data = data;
    player->handle = -1;
    sndpps.players[i] = player;
    SNDSYS_leavecritical();
    return i;
}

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
    unsigned char channels;
    int mode, i;
    int started = 0;

    header.channels = channels = format->channels;
    header.rendermode = attr->rendermode;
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
        player->buffers[i] = attr->stretch[i];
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
        v->baseAzimuth = 0;
        v->azimuth = opts->azimuth;
        v->bank = -1;
        v->detune = attr->detune;
        v->pitchMult = opts->pitchMult;
        v->fadeRate = 0;
        v->volume = opts->volume * 65536;
        v->envTime = 0x7fffffff;
        v->envLevel = 127 << 16;
        v->envRate = 0;
        v->soundVolume = attr->volume;
        v->pitchWheel = opts->pitchWheel;
        v->envStages = 1;
        v->envStage = 0;
        v->unknown5e = 0;
        v->fxSend[0] = attr->fxSend;
        v->dryLevel = opts->dryLevel;
        v->fxLevel[0] = opts->fxLevel;
        v->wheelRange = attr->wheelRange * 100;
        v->patchKey = 0;
        v->lastOfPatch = 0;
        v->envelope = 0;
        v->volumeCurve = 0;
        v->wheelCurve = 0;
        v->volLfo = 0;
        v->pitchLfo = 0;
        for (i = 0; i < format->channels; ++i)
            v->azimuths[i] = attr->azimuths[i];
        v->length = 0;
        v->loopEnd = -1;
        v->rate = format->rate;
        v->type = format->type;
        v->channelCount = format->channels;
        v->pitch = 0;
        v->rendermode = mode;
        iSNDcalcpitch(voice);
        iSNDcalcvol(voice);
        SNDI_calcfxlevel(0, voice);
        int result = SNDPLATFORM_packetplay(index, voice, opts->timeMult, opts->unknown12,
                                            opts->lowpass, opts->highpass, format, attr);
        if (result >= 0)
            break;
        for (i = 0; i < channels; ++i)
            SNDVOICEI_free(sndgs.voices[voice].channels[i]);
        player->handle = result;
    }
    return player->handle;
}

extern "C" void SNDstop(int);
void SNDPKTPLAYI_flushcallbackdata(void);
void SNDMEMI_free(void*);
void SNDPLATFORM_packetplaydestroy(int);

extern "C" int SNDPKTPLAY_submit(int index, SNDPKTSUBMIT* submit) {
    SNDPKTPLAYER* player = sndpps.players[index];
    SNDPKTPLAYPACKET* packet;
    int i;
    int sequence;

    for (i = 0; i < player->format.channels; i++) {
        if (player->queued[i] >= player->maxpackets - 1)
            return -13;
    }
    packet = &player->packets[player->write];
    packet->frames = submit->frames;
    packet->first = submit->first;
    packet->sequence = player->sequence;
    for (i = 0; i < player->format.channels; i++) {
        packet->data[i] = submit->data[i];
        player->queued[i]++;
    }
    player->frames += submit->frames;
    sequence = player->sequence;
    player->sequence++;
    player->write++;
    if (player->write >= player->maxpackets)
        player->write = 0;
    return sequence;
}

extern "C" int SNDPKTPLAY_submitspace(int index) {
    SNDPKTPLAYER* player = sndpps.players[index];
    int most = 0;
    int i;

    for (i = 0; i < player->format.channels; i++) {
        if (player->queued[i] >= most)
            most = player->queued[i];
    }
    return player->maxpackets - most - 1;
}

extern "C" int SNDPKTPLAY_framesoutstanding(int index) {
    SNDPKTPLAYER* player = sndpps.players[index];

    return player->frames + player->pending;
}

extern "C" int SNDPKTPLAY_purge(int, int, int) {
    return -15;
}

extern "C" int SNDPKTPLAY_stop(int index) {
    SNDPKTPLAYER* player = sndpps.players[index];
    int i;

    SNDstop(player->handle);
    SNDPKTPLAYI_flushcallbackdata();
    SNDPKTPLAY_purge(index, 0, 0x7fffffff);
    player->handle = -1;
    for (i = 0; i < player->format.channels; i++) {
        if (player->buffers[i])
            SNDMEMI_free(player->buffers[i]);
    }
    return 0;
}

extern "C" int SNDPKTPLAY_destroy(int index) {
    SNDPLATFORM_packetplaydestroy(index);
    sndpps.players[index] = 0;
    return 0;
}

/* inferred: defers a callback until the next flush */
static inline void addcallback(int type, int index, int data) {
    SNDPKTCALLBACK* callback = &sndpps.callbacks[sndpps.count];

    callback->type = type;
    callback->player = index;
    callback->data = data;
    sndpps.count++;
}

/* inferred: releases the oldest packet not yet released */
static inline void releasepacket(SNDPKTPLAYER* player, int index) {
    SNDPKTPLAYPACKET* packet = &player->packets[player->released];

    if (player->release) {
        SNDPKTCALLBACK* callback = &sndpps.callbacks[sndpps.count];

        callback->type = 1;
        callback->player = index;
        callback->data = (int)packet->data[0];
        sndpps.count++;
    }
    player->released++;
    if (player->released >= player->maxpackets)
        player->released = 0;
}

void* SNDPKTPLAYI_get(int index, int channel, int* frames, int* first) {
    SNDPKTPLAYER* player = sndpps.players[index];
    SNDPKTPLAYPACKET* packet;
    int i = 0;
    int ready = 1;
    int consumed = 1;

    for (; i < player->format.channels; i++) {
        if (player->readcount[i] <= player->releasedcount)
            ready = 0;
    }
    if (ready) {
        SNDPKTPLAYPACKET* oldest = &player->packets[player->released];

        if (player->release) {
            SNDPKTCALLBACK* entry = &sndpps.callbacks[sndpps.count];

            entry->type = 1;
            entry->player = index;
            entry->data = (int)oldest->data[0];
            sndpps.count++;
        }
        player->released++;
        player->releasedcount++;
        if (player->released >= player->maxpackets)
            player->released = 0;
    }
    if (player->queued[channel] == 0)
        return 0;
    packet = &player->packets[player->read[channel]];
    i = 0;
    *frames = packet->frames;
    *first = packet->first;
    player->read[channel]++;
    player->readcount[channel]++;
    do {
        if (player->readcount[i] <= player->consumedcount)
            consumed = 0;
        i++;
    } while (consumed == 1 && i < player->format.channels);
    if (consumed) {
        player->consumedcount++;
        player->frames -= packet->frames;
        player->pending += packet->frames;
    }
    if (player->read[channel] >= player->maxpackets)
        player->read[channel] = 0;
    player->queued[channel]--;
    {
        void* result = (void*)-1;
        void* data = packet->data[channel];

        if (data)
            result = data;
        return result;
    }
}

void SNDPKTPLAYI_freeframes(int index, int channel, int frames) {
    SNDPKTPLAYER* player = sndpps.players[index];

    if (channel != player->primary)
        return;
    player->pending -= frames;
    if (player->framesdone)
        addcallback(0, index, frames);
}

void SNDPKTPLAYI_flushcallbackdata(void) {
    int i;

    for (i = 0; i < sndpps.count; i++) {
        SNDPKTPLAYER* player;
        SNDPKTCALLBACK* callback = &sndpps.callbacks[i];

        player = sndpps.players[callback->player];

        if (callback->type == 0)
            player->framesdone(callback->player, callback->data, player->data);
        else
            player->release((void*)callback->data, player->data);
    }
    sndpps.count = 0;
}
