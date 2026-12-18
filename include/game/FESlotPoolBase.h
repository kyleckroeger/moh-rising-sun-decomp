#ifndef GAME_FE_SLOT_POOL_BASE_H
#define GAME_FE_SLOT_POOL_BASE_H
// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#pragma interface
#include "FEngLists.h"
extern "C" void *DWI_alloc(const char *, int, int);

class FESlotPool : public FEMinNode {
  public:
    FEMinList nodes;         // +0x0c
    unsigned long blockSize; // +0x1c
    FESlotPool(unsigned long size) : blockSize(size) {}
    void *operator new(unsigned int size, const char *label) { return DWI_alloc(label, size, 256); }
    unsigned char *Alloc();
    int Free(unsigned char *);
};
#endif
