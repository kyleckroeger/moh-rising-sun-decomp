// The CRC calculator of source/system/crc.h. See docs/Script.md.
#ifndef GAME_CRC_H
#define GAME_CRC_H
#include "DwiNew.h"

// Seven words, as the 28-byte allocations and the three functions with symbols show: Reset, operator+= and u4Reflect.
// The names of the members and of the other functions are inferred.
//
// The other functions stand first because callers expand them but call those three: the compiler finishes in-class
// bodies in order, so a body can't be expanded in one before it.
class CCRC {
  public:
    unsigned int width;      // +0x00: number of CRC bits.
    unsigned int mask;       // +0x04: retained bits after each step.
    unsigned int polynomial; // +0x08
    unsigned int initial;    // +0x0c
    unsigned int reflect;    // +0x10: nonzero selects input/output reflection.
    unsigned int finalXor;   // +0x14
    unsigned int value;      // +0x18: running CRC.

    // The original header had four allocating inlines nine lines apart, so four presets are likely. Only this one is
    // called.
    static CCRC *New32() {
        CCRC *crc = new ("source/system/crc.h:241") CCRC;
        crc->width = 32;
        crc->polynomial = 0x04c11db7;
        crc->reflect = 1;
        crc->initial = 0xffffffff;
        crc->finalXor = 0xffffffff;
        crc->mask = 0xffffffff;
        crc->Reset();
        return crc;
    }
    // Stand-ins: only the labels of the other three survive, in the string pool of every file that includes this header.
    static CCRC *NewUnknown250() { return new ("source/system/crc.h:250") CCRC; }
    static CCRC *NewUnknown259() { return new ("source/system/crc.h:259") CCRC; }
    static CCRC *NewUnknown268() { return new ("source/system/crc.h:268") CCRC; }

    void Add(const unsigned char *bytes, unsigned int count) {
        while (count) {
            *this += *bytes;
            ++bytes;
            --count;
        }
    }
    void Add(const char *text) {
        while (*text)
            *this += (unsigned char)*text++;
    }
    unsigned int GetValue() {
        if (reflect)
            return finalXor ^ u4Reflect(value, width);
        return finalXor ^ value;
    }

    void Reset() { value = initial; }
    void operator+=(unsigned char byte) {
        unsigned int top = 1U << (width - 1);
        unsigned int input = byte;
        if (reflect)
            input = u4Reflect(input, 8);
        value ^= input << (width - 8);
        for (int i = 0; i < 8; ++i) {
            if (value & top)
                value = (value << 1) ^ polynomial;
            else
                value <<= 1;
            value &= mask;
        }
    }
    unsigned int u4Reflect(unsigned int input, unsigned int bits) {
        unsigned int remaining = input;
        for (unsigned int i = 0; i < bits; ++i) {
            if (remaining & 1)
                input |= 1U << (bits - 1 - i);
            else
                input &= ~(1U << (bits - 1 - i));
            remaining >>= 1;
        }
        return input;
    }
};

#endif
