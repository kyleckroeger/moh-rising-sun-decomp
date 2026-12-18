#ifndef GAME_FESLOTNODE_H
#define GAME_FESLOTNODE_H
// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#pragma interface
#include "FEMinNode.h"
extern "C" void *DWI_alloc(const char *, int, int);

class FESlotNode : public FEMinNode {
  public:
    unsigned short blockSize; // +0x0c
    unsigned short used;      // +0x0e
    unsigned char mask[4];    // +0x10; bit n is set when block n is in use.
    unsigned char *blocks;    // +0x14
    FESlotNode(unsigned short size);
    virtual ~FESlotNode();
    void *operator new(unsigned int size, const char *label) { return DWI_alloc(label, size, 256); }
    unsigned char *AllocBlock();
    void FreeBlock(unsigned char *);
    bool Contains(unsigned char *p) const { return p >= blocks && p < blocks + blockSize * 32; }
};
#endif
