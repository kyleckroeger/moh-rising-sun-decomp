// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "FEngElements.h"

inline void *operator new(unsigned int size, const char *label) { return DWI_alloc(label, size, 256); }

FESimpleImage::~FESimpleImage() {}

FEObject *FESimpleImage::Clone(bool deep) {
    return new ("source/FEngine/FESimpleImage.h:30") FESimpleImage(*this, deep);
}
