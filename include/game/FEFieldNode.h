#ifndef GAME_FEFIELDNODE_H
#define GAME_FEFIELDNODE_H
// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#pragma interface
#include "FEngLists.h"
#include "FEngStrings.h"

class FEFieldNode : public FENode {
  public:
    long keyType;          // +0x14
    long size;             // +0x18
    long offset;           // +0x1c
    unsigned char *value;  // +0x20
    FEFieldNode() : size(0), offset(0), value(0) {}
    void *operator new(unsigned int size, const char *label) { return DWI_alloc(label, size, 256); }
    virtual ~FEFieldNode();
    void SetDefault(void *);
};
#endif
