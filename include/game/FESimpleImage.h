// AI-assisted reconstruction from GR8E69. See docs/Frontend.md. The header name follows the source file's.
#ifndef GAME_FESIMPLE_IMAGE_H
#define GAME_FESIMPLE_IMAGE_H
#pragma interface
#include "FEObject.h"

class FESimpleImage : public FEObject {
  public:
    FESimpleImage(unsigned long objectType) { type = objectType; }
    FESimpleImage(const FESimpleImage &source, bool deep) : FEObject(source, deep) {}
    virtual ~FESimpleImage();
    virtual FEObject *Clone(bool);
};
#ifdef GAME_WHOLE_FILE
inline FESimpleImage::~FESimpleImage() {}
inline FEObject *FESimpleImage::Clone(bool deep) {
    return new ("source/FEngine/FESimpleImage.h:30") FESimpleImage(*this, deep);
}
#endif
#endif
