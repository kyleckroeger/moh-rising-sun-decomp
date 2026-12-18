// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "FEngLists.h"

#include "FEngStrings.h"
inline void *operator new(unsigned int size, const char *label) { return DWI_alloc(label, size, 256); }

FEObject *FEGroup::Clone(bool deep) {
    return new ("source/FEngine/FEGroup.h:31") FEGroup(*this, true, deep);
}

void FEMinList::Purge() {
    FEMinNode *node = RemHead();
    while (node) {
        delete node;
        node = RemHead();
    }
}
