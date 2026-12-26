#ifndef RCMP_MAD_CODEC_H
#define RCMP_MAD_CODEC_H

#include "Rcmp.h"

// The codec's allocation. Both MAD files' .rodata start with its empty label, which is why they share this header.
inline void *RCMP::CODEC::operator new(unsigned int size) {
    return RCMP::rcmp_sys.Allocate("", size);
}

#endif
