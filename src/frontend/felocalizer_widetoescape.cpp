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
struct LocaleInputByte {
    unsigned char byte;

    char Character() const { return (char)byte; }
    bool IsDigit() const { return byte >= '0' && byte <= '9'; }
    int Digit() const { return Character() - '0'; }
};

int FELocalizer::ReadString(short *out, char *data, unsigned long &offset, unsigned long size) {
    bool escaped = false;
    short value = 0;
    unsigned long i;
    for (i = offset; i < size; ++i) {
        LocaleInputByte input = { (unsigned char)data[i] };
        if (input.Character() == '\r' || input.Character() == '\n') break;
        if (escaped) {
            if (input.byte == '\\') {
                *out++ = value;
                escaped = false;
            } else if (input.IsDigit()) {
                int digit = input.Digit();
                value = value * 10 + digit;
            }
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
