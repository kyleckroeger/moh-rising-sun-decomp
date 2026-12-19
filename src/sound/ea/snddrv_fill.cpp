// AI-assisted adaptation of kyleckroeger's Frontline snddrv.c (CC0).
// GR8E69 evidence and provenance in docs/research/frontline-mixer.md.
#include "SoundDriverWork.h"

// The driver stores the packet's size and read offset in bytes, while
// SNDPKTPLAYI_get and the per-half counters measure 16-bit sample frames.
struct SNDDRVPKTCHAN {
    unsigned char buffer[9600];
    unsigned char *staging[6];
    signed char voice;
    unsigned char half;
    signed char countdown;
    unsigned char channels;
    unsigned char *dsp[6];
    int middle;
    short consumed[6];
    unsigned char *packet[6];
    int size;
    int offset;
};
struct CHANPUB {
    char pad00[35];
    unsigned char channels;
};

extern "C" void SNDI_memcpy(void*, const void*, int);
extern "C" void DCFlushRange(void*, unsigned long);
int SNDDRV_dmapost(unsigned long, void*, void*, unsigned long, int);
void *SNDPKTPLAYI_get(int, int, int*, int*);

void SNDDRV_fillbufwithpackets(int handle, SNDDRVPKTCHAN* chan, CHANPUB* pub) {
    int count;
    int avail;
    int i;
    int first;
    int remaining = 1536;
    int size;
    unsigned char* src[6];

    while (remaining > 0) {
        if (!chan->packet[0]) {
            for (i = 0; i < pub->channels; i++)
                chan->packet[i] = (unsigned char*)SNDPKTPLAYI_get(handle, i, &size, &first);
            chan->offset = 0;
            chan->size = size << 1;
        }
        count = remaining;
        if (chan->packet[0]) {
            avail = chan->size - chan->offset;
            if (avail <= 0) {
                chan->packet[0] = 0;
                continue;
            }
            if (remaining > avail)
                count = avail;
            chan->consumed[chan->half] += count >> 1;
            for (i = 0; i < pub->channels; i++)
                src[i] = chan->packet[i] + chan->offset;
            chan->offset += count;
        } else {
            for (i = 0; i < pub->channels; i++)
                src[i] = snddrv.silencebuffer;
        }
        for (i = 0; i < pub->channels; i++)
            SNDI_memcpy(chan->staging[i] + (1536 - remaining), src[i], count);
        remaining -= count;
    }
    for (i = 0; i < pub->channels; i++) {
        DCFlushRange(chan->staging[i], 1536);
        SNDDRV_dmapost(1, chan->staging[i], chan->dsp[i] + chan->half * 1536, 1536, -1);
    }
}
