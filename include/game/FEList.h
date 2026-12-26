// AI-assisted reconstruction from GR8E69. See docs/Frontend.md. The header name follows the source file's.
#ifndef GAME_FELIST_H
#define GAME_FELIST_H
#pragma interface
#include "FEMinNode.h"
#include "FEMinList.h"

class FENode : public FEMinNode {
  public:
    char *name;         // +0xc
    unsigned long hash; // +0x10
    FENode();
    virtual ~FENode();
    int SetName(const char *);
};

class FEList : public FEMinList {
  public:
    virtual ~FEList();
    FENode *FindNode(const char *, FENode *) const;
    FENode *FindNode(const char *) const;
};

int FEStricmp(const char *, const char *);

#include "FEListInline.h"
#endif
