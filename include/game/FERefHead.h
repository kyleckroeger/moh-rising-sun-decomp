#ifndef GAME_FEREFHEAD_H
#define GAME_FEREFHEAD_H
// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#pragma interface
#include "FERefList.h"

inline FEMinNode *FERefList::GetHead() const {
    return isReference ? ((FERefList *)head)->GetHead() : head;
}
#endif
