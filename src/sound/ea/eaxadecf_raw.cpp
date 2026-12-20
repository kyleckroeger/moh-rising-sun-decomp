// AI-assisted reconstruction from GR8E69. See docs/research/audio-exact.md.
#include "SndEAXA.h"
#include <string.h>

namespace Snd {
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
} // namespace Snd
