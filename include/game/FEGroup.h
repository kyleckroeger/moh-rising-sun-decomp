#ifndef GAME_FEGROUP_H
#define GAME_FEGROUP_H
// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#pragma interface
#include "FEObject.h"

class FEGroup : public FEObject {
  public:
    FEObject *FindChild(unsigned long) const;
    FEObject *FindChild(const char *) const;
    FEGroup(unsigned long objectType) { type = objectType; }
    FEGroup(const FEGroup &, bool, bool);
    virtual FEObject *Clone(bool);
    FEMinList childList; // +0x58
};
#ifdef GAME_WHOLE_FILE
inline FEObject *FEGroup::Clone(bool deep) {
    return new ("source/FEngine/FEGroup.h:31") FEGroup(*this, true, deep);
}
#endif
#endif
