#ifndef GAME_ENDIAN_H
#define GAME_ENDIAN_H

// Target-specific scalar and template conversions. See docs/BPD.md.
void ChangeEndian(unsigned int &);
void ChangeEndian(float &);
void ChangeEndian(int &);
void ChangeEndian(unsigned short &);
void ChangeEndian(short &);

// ProDG, big-endian 32-bit target. Only the active two or four bytes
// participate in the swap. The eight-byte scratch union is local.
template <class T> static inline void SwapObjectBytes(T &value) {
    typedef char SupportedSize[sizeof(T) == 2 || sizeof(T) == 4 ? 1 : -1];
    union {
        T word;
        unsigned char bytes[8];
    } copy;
    copy.word = value;
    unsigned char temp = copy.bytes[0];
    copy.bytes[0] = copy.bytes[sizeof(T) - 1];
    copy.bytes[sizeof(T) - 1] = temp;
    if (sizeof(T) == 4) {
        temp = copy.bytes[1];
        copy.bytes[1] = copy.bytes[2];
        copy.bytes[2] = temp;
    }
    value = copy.word;
}

template <class T> void ChangeEndian(T &value) {
    SwapObjectBytes(value);
}
#endif
