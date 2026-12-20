// AI-assisted reconstruction from GR8E69. See docs/research/audio-exact.md.
#include "SndEAXA.h"

namespace Snd {
int CEAXABLKDecf::Decode(float **output, int count) {
    int decoded = 0;
    int i;
    packet.out = *output;
    if (!frames)
        return 0;

    int remaining = frames <= count ? frames : count;
    int take;
    if (buffered) {
        if (buffered > remaining) take = remaining;
        else take = buffered;
        for (i = 0; i < take; ++i) {
            *packet.out = *read;
            ++packet.out;
            ++read;
        }
        remaining -= take;
        frames -= take;
        buffered -= take;
        decoded += take;
    }

    int whole = remaining / 28 * 28;
    int tail = remaining - whole;
    packet.count = whole;
    if (whole > 0) {
        decodexac(&packet);
        frames -= whole;
        decoded += whole;
    }
    if (tail > 0) {
        float *destination = packet.out;
        packet.count = tail;
        packet.out = buffer;
        i = 0;
        decodexac(&packet);
        frames -= tail;
        read = packet.out + packet.count;
        buffered = -packet.count;
        packet.out -= 28;
        for (; i < tail; ++i)
            destination[i] = packet.out[i];
        decoded += tail;
    }
    if (frames <= 0)
        buffered = 0;
    return decoded;
}
} // namespace Snd
