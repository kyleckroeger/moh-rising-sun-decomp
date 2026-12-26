// AI-assisted reconstruction from GR8E69 locale.cpp of the memory-card library: looking up and filling in message texts; see docs/research/card-support.md.
#include "RealmcInterfaceImp.h"
#include <stdarg.h>
// Inferred: va_start written as a copy of the record __builtin_saveregs builds, so the copy is inline.
#define VA_START(ap) (*(ap) = *(__va_list_tag *)__builtin_saveregs())
extern "C" unsigned int strlen(const char *);
extern "C" int atoi(const char *);
extern "C" unsigned short *LOCALE_getstr(const void *, int);
namespace Realmc {
static unsigned short gTrcMsgBuffer[5][2048];
static int gTrcMsgBufferIndex = 0;

Locale::Locale() { file = 0; }
Locale::~Locale() {}

void Locale::SetTrcFile(const void *value) { file = value; }

unsigned short *Locale::GetString(int id, char *signature, ...) {
    int count = signature ? strlen(signature) : 0;
    va_list values;
    VA_START(values);
    int arguments[7];
    const char *type = signature;
    for (int i = 0; i < count; i++, type++) {
        switch (*type) {
        // The original legacy va-ppc.h reads char directly despite default
        // argument promotion; retain that target ABI behavior.
        case 'c': arguments[i] = va_arg(values, char); break;
        case 'd': arguments[i] = va_arg(values, int); break;
        case 'p': arguments[i] = (int)va_arg(values, void *); break;
        case 's': arguments[i] = (int)va_arg(values, unsigned short *); break;
        }
    }
    va_end(values);
    unsigned short *string = LOCALE_getstr(file, id);
    if (!string) return 0;
    short *source = (short *)string;
    int slot = gTrcMsgBufferIndex;
    unsigned short *out = gTrcMsgBuffer[slot];
    bool substitution = false;
    do {
        if (substitution) {
            int index = atoi((const char *)source + 1) - 1;
            switch (signature[index]) {
            case 's': {
                const unsigned short *text = (const unsigned short *)arguments[index];
                while (*text) *out++ = *text++;
                break;
            }
            case 'd': {
                int number = arguments[index];
                if (number < 0) {
                    number = -number;
                    *out++ = '-';
                }
                char digits[24];
                int remaining = number;
                int length = 0;
                do {
                    length++;
                    remaining /= 10;
                } while (remaining);
                digits[length] = 0;
                do {
                    digits[--length] = number % 10 + '0';
                    number /= 10;
                } while (length);
                const char *digit = digits;
                while (*digit) *out++ = *digit++;
                break;
            }
            }
            substitution = false;
        } else {
            if (*source == '%')
                substitution = true;
            else if (*source != '"')
                *out++ = *source;
        }
    } while (*source++);
    *out = 0;
    gTrcMsgBufferIndex = (gTrcMsgBufferIndex + 1) % 5;
    return gTrcMsgBuffer[slot];
}

// wchar_t is 32 bits wide here, though the texts are 16-bit: it scans pairs of letters.
int Locale::GetWstrLength(const wchar_t *text) {
    int length = 0;
    if (text) while (*text++) length++;
    return length;
}
} // namespace Realmc
