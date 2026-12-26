#ifndef GAME_FEMINLIST_H
#define GAME_FEMINLIST_H
// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "FEMinNode.h"

class FEMinList {
  public:
    int count;       // +0x0
    FEMinNode *head; // +0x4
    FEMinNode *tail; // +0x8
    FEMinList() { head = 0; tail = 0; count = 0; }
    virtual ~FEMinList() { Purge(); } // table at +0xc
    void Purge() {
        FEMinNode *node = RemHead();
        while (node) {
            delete node;
            node = RemHead();
        }
    }
    void AddTail(FEMinNode *node) { AddNode(tail, node); }
    void AddNode(FEMinNode *, FEMinNode *);
    FEMinNode *RemNode(FEMinNode *);
    FEMinNode *RemHead();
    FEMinNode *FindNode(unsigned long) const;
};
#endif
