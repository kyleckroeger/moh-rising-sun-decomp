#ifndef GAME_FEIMAGE_H
#define GAME_FEIMAGE_H
// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#pragma interface
#include "FEObject.h"

class FEImage : public FEObject {
  public:
    FEImage(unsigned long objectType) : unknown_58(0) { type = objectType; }
    FEImage(const FEImage &source, bool deep) : FEObject(source, deep) {
        unknown_58 = source.unknown_58;
    }
    virtual ~FEImage() {}
    virtual FEObject *Clone(bool);
    unsigned long unknown_58; // +0x58
};
#ifdef GAME_WHOLE_FILE
inline FEObject *FEImage::Clone(bool deep) {
    return new ("source/FEngine/FEImage.h:54") FEImage(*this, deep);
}
#endif
#endif
