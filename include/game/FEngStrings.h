// FEng wide strings; see docs/Frontend.md. Class tags and methods are from symbols, member names descriptive.
#ifndef GAME_FENG_STRINGS_H
#define GAME_FENG_STRINGS_H

#include "FEngStandard.h"

unsigned long GetStringLength(const short *);
template <class T> void CopyString(short *out, const T *in) {
    if (out) {
        if (in) {
            while (*in)
                *out++ = *in++;
        }
        *out = 0;
    }
}
template <class T> void CopyString(short *out, const T *in, unsigned long capacity) {
    if (out && capacity) {
        if (in) {
            unsigned long i = 0;
            --capacity; // Room for the terminator.
            while (*in) {
                if (capacity == i) break;
                *out++ = *in++;
                i++;
            }
        }
        *out = 0;
    }
}

class FEWideString {
  public:
    FEWideString();
    FEWideString(const short *);
    FEWideString(const FEWideString &);
    ~FEWideString();
    FEWideString &operator=(const FEWideString &);
    FEWideString &operator=(const short *);
    FEWideString &operator=(const char *);
    unsigned long Length() const;
    void SetLength(unsigned long);
    char *Convert(char *) const;
    short *AllocateString(unsigned long);
    void ConvertFromSpecial(char *);

    short *text;           // +0x0
    unsigned long capacity; // +0x4
};

#endif
