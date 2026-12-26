// AI-assisted reconstruction from GR8E69. See docs/Frontend.md. The header name follows the source file's.
#ifndef GAME_FEMSG_TARGET_LIST_H
#define GAME_FEMSG_TARGET_LIST_H
#pragma interface
#include "FEngStandard.h"

class FEObject;
// A growable array of the objects that receive one message.
class FEMsgTargetList {
  public:
    unsigned long message;   // +0x0
    unsigned long allocated; // +0x4
    unsigned long count;     // +0x8
    FEObject **targets;      // +0xc
    FEMsgTargetList() : message(0), allocated(0), count(0), targets(0) {}
    ~FEMsgTargetList() { delete[] targets; }
    void Allocate(unsigned long);
    void AppendTarget(FEObject *);
};
#endif
