// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SNDBank.h"
#include "SNDGlobals.h"

int SNDI_validrendermode(int* index, SNDIPATCHHEADER* header) {
    int result = 0;
    for (; *index < sndgs.opts.rendermodeCount; ++*index) {
        int primary = sndgs.opts.rendermodes[*index] & 0x71c;
        if (header->rendermode & 0x71c) {
            result = header->rendermode & primary;
            // The original branches through a separate rejection block here.
            if (!result) {
                result = 0;
                continue;
            }
        } else {
            result = primary;
        }
        int flags = sndgs.opts.rendermodes[*index] & 0xe0;
        if (header->rendermode & 0xe0) {
            flags &= header->rendermode;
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
