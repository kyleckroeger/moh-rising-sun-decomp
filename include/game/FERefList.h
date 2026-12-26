#ifndef GAME_FEREFLIST_H
#define GAME_FEREFLIST_H
// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "FEMinNode.h"

class FERefList {
  public:
    int isReference;  // +0x0
    FEMinNode *head;  // +0x4; the referenced FERefList when isReference is set.
    FEMinNode *tail;  // +0x8
    FERefList() { head = 0; tail = 0; isReference = 0; }
    virtual ~FERefList() { if (!isReference) Purge(); } // table at +0xc
    void Purge() {
        FEMinNode *node = RemHead();
        while (node) {
            delete node;
            node = RemHead();
        }
    }
    void ReferenceList(FERefList *);
    void AddTail(FEMinNode *node) { AddNode(tail, node); }
    void AddNode(FEMinNode *, FEMinNode *);
    FEMinNode *RemNode(FEMinNode *);
    FEMinNode *RemHead();
    int GetNumElements();
    FEMinNode *GetHead() const { return isReference ? ((FERefList *)head)->GetHead() : head; }
};
#endif
