#ifndef GAME_FEFIELDNODE_H
#define GAME_FEFIELDNODE_H
// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "FEList.h"
#include "FEngStrings.h"

class FEFieldNode : public FENode {
  public:
    long keyType;          // +0x14
    long size;             // +0x18
    long offset;           // +0x1c
    unsigned char *value;  // +0x20
    FEFieldNode() : size(0), offset(0), value(0) {}
    virtual ~FEFieldNode() { if (value) delete[] value; }
    void SetDefault(void *);
};
#endif
