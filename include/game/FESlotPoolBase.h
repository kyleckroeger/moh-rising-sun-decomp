#ifndef GAME_FE_SLOT_POOL_BASE_H
#define GAME_FE_SLOT_POOL_BASE_H
// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#pragma interface
#include "FEList.h"

class FESlotPool : public FEMinNode {
  public:
    FEMinList nodes;         // +0x0c
    unsigned long blockSize; // +0x1c
    FESlotPool(unsigned long size) : blockSize(size) {}
    unsigned char *Alloc();
    int Free(unsigned char *);
};
#endif
