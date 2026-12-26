// FEng's block allocator: pools of a fixed block size, each a list of nodes of 32 blocks tracked in a
// bit mask. Class tags and file name from symbols and allocation labels; member names are descriptive.
#ifndef GAME_FE_SLOT_POOL_H
#define GAME_FE_SLOT_POOL_H
#include "FEList.h"
extern "C" void *memset(void *, int, unsigned int);

#include "FESlotNode.h"

#ifdef GAME_WHOLE_FILE
inline FESlotNode::FESlotNode(unsigned short size) : blockSize(size), used(0), blocks(0) {
    blocks = (unsigned char *)DWI_alloc("source/FEngine/FESlotPool.h:38", size * 32, 256);
    memset(mask, 0, 4);
}
#endif

class FESlotPool : public FEMinNode {
  public:
    FEMinList nodes;         // +0x0c
    unsigned long blockSize; // +0x1c
    FESlotPool(unsigned long size) : blockSize(size) {}
    unsigned char *Alloc();
    int Free(unsigned char *);
};

// Holds its list of FESlotPools as a member: the image has no table for this class.
class FEMultiPool {
  public:
    FEMinList pools;
    unsigned char *Alloc(unsigned long);
    void Free(unsigned char *);
};
#endif
