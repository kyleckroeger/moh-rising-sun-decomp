// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
#ifdef DECOMP_COMPARE
#include "FELocalizer.h"
int FELocalizer::ReadString(short *out, char *data, unsigned long &offset, unsigned long size) {
    bool escaped = false;
    short value = 0;
    unsigned long i;
    for (i = offset; i < size; ++i) {
        if (data[i] == '\r' || data[i] == '\n') break;
        unsigned char u = data[i];
        if (escaped) {
            if ((unsigned char)data[i] == '\\') { *out++ = value; escaped = false; }
            else if ((unsigned char)data[i] >= '0' && (unsigned char)data[i] <= '9') value = value * 10 + ((char)u - '0');
        } else if (data[i] == '\\') {
            char next;
            if (i + 1 < size && (next = data[i + 1]) == '\\') *out++ = next;
            else { escaped = true; value = 0; }
        } else *out++ = data[i];
    }
    *out = 0;
    while (i < size && (data[i] == '\r' || data[i] == '\n')) ++i;
    offset = i;
    return i < size;
}
#endif
