// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "FEngElements.h"

inline void *operator new(unsigned int size, const char *label) { return DWI_alloc(label, size, 256); }

FEObject *FEColoredImage::Clone(bool deep) {
    return new ("source/FEngine/FEColoredImage.h:43") FEColoredImage(*this, deep);
}
