// FEng field/type nodes; symbol-backed class names and observed member offsets.
#ifndef GAME_FE_TYPE_NODE_H
#define GAME_FE_TYPE_NODE_H
#pragma interface
#include "FEList.h"
#include "FEngStrings.h"
#include "FEFieldNode.h"
class FETypeNode : public FENode {
  public:
    FEMinList fields;      // +0x14
    unsigned long type;    // +0x24
    FETypeNode() {}
    void AddField(const char *, long);
    void UpdateOffsets();
    FEFieldNode *GetField(const char *);
};
extern unsigned long FEKeyTypeSize[];
#endif
