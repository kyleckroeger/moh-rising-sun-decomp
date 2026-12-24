// FELocalizer: escaping characters outside the printable range as \\NNN\\.
#include "FELocalizer.h"
// A private helper of FELocalizer.cpp, defined earlier in the original file.
char *ItoA(char *, unsigned long);

void FELocalizer::WideToEscapeString(char *out, const short *in) {
    if (!in) {
        *out = 0;
        return;
    }
    while (*in) {
        if ((unsigned short)*in >= 31 && (unsigned short)*in <= 127) {
            *out++ = *in++;
        } else {
            *out++ = '\\';
            out = ItoA(out, *in++);
            *out++ = '\\';
        }
    }
    *out = 0;
}

// AI-assisted GR8E69 reconstruction. See docs/research/feng-packages.md.
#ifdef DECOMP_COMPARE
int FELocalizer::ReadString(short *out, char *data, unsigned long &offset, unsigned long size) {
    bool escaped = false;
    short value = 0;
    unsigned long i;
    for (i = offset; i < size; ++i) {
        unsigned char u = data[i];
        if (u == '\r' || u == '\n') break;
        if (escaped) {
            if (u == '\\') { *out++ = value; escaped = false; }
            else if (u >= '0' && u <= '9') value = value * 10 + ((char)u - '0');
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
