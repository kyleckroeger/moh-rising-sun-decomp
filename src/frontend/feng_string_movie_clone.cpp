// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "FEngElements.h"

inline void *operator new(unsigned int size, const char *label) { return DWI_alloc(label, size, 256); }

FEString::~FEString() {
    if (label)
        delete[] label;
}

FEObject *FEString::Clone(bool deep) {
    return new ("source/FEngine/FEString.h:98") FEString(*this, deep);
}

FEMovie::~FEMovie() {}

FEObject *FEMovie::Clone(bool deep) {
    return new ("source/FEngine/FEMovie.h:34") FEMovie(*this, deep);
}
