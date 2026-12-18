#ifndef GAME_FEANIMIMAGE_H
#define GAME_FEANIMIMAGE_H
// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#pragma interface
#include "FEImage.h"

class FEAnimImage : public FEImage {
  public:
    FEAnimImage(unsigned long objectType) : FEImage(objectType) {}
    FEAnimImage(const FEAnimImage &source, bool deep) : FEImage(source, deep) {}
    virtual FEObject *Clone(bool);
};
#endif
