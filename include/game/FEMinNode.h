#ifndef GAME_FEMINNODE_H
#define GAME_FEMINNODE_H
// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#pragma interface

class FEMinNode {
  public:
    FEMinNode *next; // +0x0
    FEMinNode *prev; // +0x4
    FEMinNode() { prev = next = (FEMinNode *)0xabadcafe; }
    virtual ~FEMinNode() {} // table at +0x8
};
#endif
