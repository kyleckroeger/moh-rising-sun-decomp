// AI-assisted reconstruction from GR8E69. See docs/research/audio-exact.md.
#include "SndEAXA.h"

namespace Snd {
extern float xafilterf[2][4];
extern float xatablef[16][16];
void process_raw_block(MXAPACKETF *);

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
} // namespace Snd
