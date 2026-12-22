// AI-assisted GR8E69 reconstruction. See docs/research/ea-shape.md.
#include "EAShape.h"

// Stream validity and a terminating command are assumed by the original.
extern "C" int sizerefpack(const unsigned char *stream, int *packedSize) {
    int size = 0;
    if (stream) {
        const unsigned char *p = stream;
        int flags = *p++;
        flags *= 256;
        flags += *p++;
        // Optional three-byte packed length precedes the decoded length.
        if (flags & 0x100)
            p += 3;

        size = *p++;
        size = (size << 8) + *p++;
        size = (size << 8) + *p++;
        if (packedSize) {
            unsigned char code;
            for (;;) {
                code = *p++;
                if (!(code & 0x80)) {
                    ++p;
                    p += code & 3;
                } else if (!(code & 0x40)) {
                    unsigned int n = *p >> 6;
                    p += 2;
                    p += n;
                    continue;
                } else if (!(code & 0x20)) {
                    p += 3;
                    p += code & 3;
                } else {
                    unsigned int run = ((code & 31) << 2) + 4;
                    if (run <= 112) {
                        p += run;
                        continue;
                    }
                    break;
                }
            }
            int length = code & 3;
            p += length;
            length = p - stream;
            *packedSize = length;
        }
    }
    return size;
}
