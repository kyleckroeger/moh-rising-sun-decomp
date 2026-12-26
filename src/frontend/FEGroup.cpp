// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
// FEGroup's child lookups by hash and by name.
#include "FEGroup.h"
#include "FEHash.h"

FEGroup::FEGroup(const FEGroup &other, bool children, bool referenceScripts)
    : FEObject(other, referenceScripts) {
    if (children) {
        for (FEObject *node = (FEObject *)other.childList.head; node; node = (FEObject *)node->next)
            childList.AddTail(node->Clone(referenceScripts));
    }
}

FEObject *FEGroup::FindChild(unsigned long hash) const {
    FEObject *child = (FEObject *)childList.head;
    while (child && child->hash != hash) child = (FEObject *)child->next;
    return child;
}
FEObject *FEGroup::FindChild(const char *name) const { return FindChild(FEHashUpper(name)); }
