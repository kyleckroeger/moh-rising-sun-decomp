// EA's EA-XA block decoder to float samples (eaxadecf.cpp). decodexac decodes 28-sample blocks through the filter
// coefficients (xafilterf) and the per-shift sample table (xatablef), keeping the last two samples in the request.
// AI-assisted reconstruction from GR8E69. See docs/Sound.md and docs/research/audio-exact.md.
#include "SndEAXA.h"
#include <string.h>

namespace Snd {
/* the ADPCM filters' two coefficients */
float xafilterf[2][4] = {
    {0.0f, 0.9375f, 1.796875f, 1.53125f},
    {0.0f, 0.0f, -0.8125f, -0.859375f},
};
/* a nibble's value for each shift */
float xatablef[16][16] = {
    {0.0f, 4096.0f, 8192.0f, 12288.0f, 16384.0f, 2.048e+04f, 24576.0f, 28672.0f, -32768.0f, -28672.0f, -24576.0f, -2.048e+04f, -16384.0f, -12288.0f, -8192.0f, -4096.0f},
    {0.0f, 2048.0f, 4096.0f, 6144.0f, 8192.0f, 1.024e+04f, 12288.0f, 14336.0f, -16384.0f, -14336.0f, -12288.0f, -1.024e+04f, -8192.0f, -6144.0f, -4096.0f, -2048.0f},
    {0.0f, 1024.0f, 2048.0f, 3072.0f, 4096.0f, 5.12e+03f, 6144.0f, 7168.0f, -8192.0f, -7168.0f, -6144.0f, -5.12e+03f, -4096.0f, -3072.0f, -2048.0f, -1024.0f},
    {0.0f, 512.0f, 1024.0f, 1536.0f, 2048.0f, 2.56e+03f, 3072.0f, 3584.0f, -4096.0f, -3584.0f, -3072.0f, -2.56e+03f, -2048.0f, -1536.0f, -1024.0f, -512.0f},
    {0.0f, 256.0f, 512.0f, 768.0f, 1024.0f, 1.28e+03f, 1536.0f, 1792.0f, -2048.0f, -1792.0f, -1536.0f, -1.28e+03f, -1024.0f, -768.0f, -512.0f, -256.0f},
    {0.0f, 128.0f, 256.0f, 384.0f, 512.0f, 6.4e+02f, 768.0f, 896.0f, -1024.0f, -896.0f, -768.0f, -6.4e+02f, -512.0f, -384.0f, -256.0f, -128.0f},
    {0.0f, 64.0f, 128.0f, 192.0f, 256.0f, 3.2e+02f, 384.0f, 448.0f, -512.0f, -448.0f, -384.0f, -3.2e+02f, -256.0f, -192.0f, -128.0f, -64.0f},
    {0.0f, 32.0f, 64.0f, 96.0f, 128.0f, 1.6e+02f, 192.0f, 224.0f, -256.0f, -224.0f, -192.0f, -1.6e+02f, -128.0f, -96.0f, -64.0f, -32.0f},
    {0.0f, 16.0f, 32.0f, 48.0f, 64.0f, 8e+01f, 96.0f, 112.0f, -128.0f, -112.0f, -96.0f, -8e+01f, -64.0f, -48.0f, -32.0f, -16.0f},
    {0.0f, 8.0f, 16.0f, 24.0f, 32.0f, 4e+01f, 48.0f, 56.0f, -64.0f, -56.0f, -48.0f, -4e+01f, -32.0f, -24.0f, -16.0f, -8.0f},
    {0.0f, 4.0f, 8.0f, 12.0f, 16.0f, 2e+01f, 24.0f, 28.0f, -32.0f, -28.0f, -24.0f, -2e+01f, -16.0f, -12.0f, -8.0f, -4.0f},
    {0.0f, 2.0f, 4.0f, 6.0f, 8.0f, 1e+01f, 12.0f, 14.0f, -16.0f, -14.0f, -12.0f, -1e+01f, -8.0f, -6.0f, -4.0f, -2.0f},
    {0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, -8.0f, -7.0f, -6.0f, -5.0f, -4.0f, -3.0f, -2.0f, -1.0f},
    {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
};

// The 0xee marker can place the next signed sample at an odd address.
struct RawSample { short value; } __attribute__((packed));

static inline void ReadShort(short &value, const unsigned char *source) {
    short sample = ((const RawSample *)source)->value;
    memcpy(&value, &sample, sizeof(sample));
}

void process_raw_block(MXAPACKETF *packet) {
    if (*packet->data != 0xee)
        return;
    short value;
    ++packet->data;
    ReadShort(value, packet->data);
    packet->state.previous0 = value;
    packet->data += 2;
    ReadShort(value, packet->data);
    packet->state.previous1 = value;
    packet->data += 2;
    for (unsigned int i = 0; i < 28; ++i) {
        ReadShort(value, packet->data);
        *packet->out = value;
        ++packet->out;
        packet->data += 2;
    }
}

void decodexac(MXAPACKETF *packet) {
    unsigned char *header = packet->data;
    // The caller provides two writable history slots before the output.
    packet->out[-2] = packet->state.previous1;
    packet->out[-1] = packet->state.previous0;
    while (packet->count > 0) {
        if (*header == 0xee) {
            process_raw_block(packet);
            packet->count -= 28;
        } else {
            int filter = *packet->data >> 4;
            packet->count -= 28;
            float a = xafilterf[0][filter];
            float b = xafilterf[1][filter];
            int shift = *packet->data & 15;
            ++packet->data;
            for (int i = 0; i < 14; ++i) {
                unsigned char code = packet->data[i];
                packet->out[0] = xatablef[shift][code >> 4]
                    + packet->out[-1] * a + packet->out[-2] * b;
                packet->out[1] = xatablef[shift][code & 15]
                    + packet->out[0] * a + packet->out[-1] * b;
                packet->out += 2;
            }
            packet->data += 14;
            packet->state.previous1 = packet->out[-2];
            packet->state.previous0 = packet->out[-1];
        }
        header = packet->data;
    }
}
void *CEAXABLKDecf::operator new(unsigned int size) {
    return CODANew(size);
}

void CEAXABLKDecf::operator delete(void *p) {
    CODADelete(p);
}

CEAXABLKDecf::CEAXABLKDecf() {
    bytes = 0;
    frames = 0;
    packet.state.previous0 = 0.0f;
    buffered = 0;
    packet.state.previous1 = 0.0f;
}

int CEAXABLKDecf::Feed(void *data, int size, int count) {
    if (!data)
        return -1;
    if (frames)
        return -1;
    frames = count;
    bytes = size;
    packet.data = (unsigned char *)data;
    return 0;
}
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
XAFSTATE CEAXABLKDecf::GetState() {
    XAFSTATE state;
    state.previous0 = packet.state.previous0;
    state.previous1 = packet.state.previous1;
    return state;
}

void CEAXABLKDecf::SetState(XAFSTATE *state) {
    packet.state.previous0 = state->previous0;
    packet.state.previous1 = state->previous1;
}
}
