// Adapted from Frontline src/ea/sst.c (CC0) with Codex. See docs/research/frontline-audio.md.
#include "SoundPacket.h"

int SNDSTRMI_calcdatarate(SNDSAMPLEFORMAT* format) {
    int channels;
    int rate;
    int bits;

    rate = format->rate;
    bits = 0;
    channels = format->channels;
    rate *= channels;
    if (format->type == 10)
        bits = 136;
    else if (format->type == 4)
        bits = 51;
    else if (format->type == 22)
        bits = 102;
    else if (format->type == 7)
        bits = 512;
    else if (format->type == 16)
        return channels * 8;
    else if (format->type == 23)
        return channels * 8;
    return rate * bits >> 8;
}
