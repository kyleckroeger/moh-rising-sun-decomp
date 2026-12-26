// AI-assisted reconstruction from GR8E69 endian.cpp: the byte swaps of the scalar types. See docs/BPD.md.
#include "change_endian_impl.h"

void ChangeEndian(unsigned int &value) {
    SwapObjectBytes(value);
}

void ChangeEndian(float &value) {
    ChangeEndian(reinterpret_cast<unsigned int &>(value));
}

void ChangeEndian(int &value) {
    ChangeEndian(reinterpret_cast<unsigned int &>(value));
}

void ChangeEndian(unsigned short &value) {
    SwapObjectBytes(value);
}

void ChangeEndian(short &value) {
    ChangeEndian(reinterpret_cast<unsigned short &>(value));
}
