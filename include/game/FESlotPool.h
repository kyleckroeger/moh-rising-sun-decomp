// FEng's block allocator: pools of a fixed block size, each a list of nodes of 32 blocks tracked in a
// bit mask. Class tags and file name from symbols and allocation labels; member names are descriptive.
#ifndef GAME_FE_SLOT_POOL_H
#define GAME_FE_SLOT_POOL_H
#pragma interface
#include "FEngLists.h"
extern "C" void *DWI_alloc(const char *, int, int);
extern "C" void *memset(void *, int, unsigned int);

#include "FESlotNode.h"

inline FESlotNode::FESlotNode(unsigned short size) : blockSize(size), used(0), blocks(0) {
    blocks = (unsigned char *)DWI_alloc("source/FEngine/FESlotPool.h:38", size * 32, 256);
    memset(mask, 0, 4);
}

#include "FESlotPoolBase.h"

class FEMultiPool : public FEMinList {
  public:
    unsigned char *Alloc(unsigned long);
    void Free(unsigned char *);
};
#endif
