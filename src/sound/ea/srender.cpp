// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundGlobals.h"
#include "SoundPacket.h"

int SNDI_validrendermode(int* index, SNDIPATCHHEADER* header) {
    int result = 0;
    for (; *index < sndgs.outputcount; ++*index) {
        int primary = sndgs.outputflags[*index] & 0x71c;
        if (header->modes & 0x71c) {
            result = header->modes & primary;
            // The original branches through a separate rejection block here.
            if (!result) {
                result = 0;
                continue;
            }
        } else {
            result = primary;
        }
        int flags = sndgs.outputflags[*index] & 0xe0;
        if (header->modes & 0xe0) {
            flags &= header->modes;
            result |= flags;
            if (!flags) {
                result = 0;
                continue;
            }
        } else {
            result |= flags;
        }
        if (header->channels != 1 && (result & 0x80)) {
            result = 0;
            continue;
        }
        if (result) {
            ++*index;
            break;
        }
    }
    return result;
}
