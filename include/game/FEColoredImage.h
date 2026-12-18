#ifndef GAME_FECOLOREDIMAGE_H
#define GAME_FECOLOREDIMAGE_H
// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#pragma interface
#include "FEImage.h"

class FEColoredImage : public FEImage {
  public:
    FEColoredImage(unsigned long objectType) : FEImage(objectType) {}
    FEColoredImage(const FEColoredImage &source, bool deep) : FEImage(source, deep) {}
    virtual FEObject *Clone(bool);
};
#endif
