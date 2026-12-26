// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneObjects.h"
#include "CSGVolume.h"

static inline bool IsHierarchyRoot(const CHierObject::HierFlags &flags) { return flags.root; }

void CHierObject::Init(CHierObject *parent, int index, int parentIndex, int point, CVector3 &offset) {
    CStaticObject::Init();
    root = parent;
    hierFlags.root = this == parent;
    firstChild = 0;
    nextSibling = 0;
    hierFlags.collided = 0;
    hierFlags.disabled = 0;
    if (IsHierarchyRoot(hierFlags)) {
        for (int i = 19; i >= 0; --i)
            subObjects[i] = 0;
    }
    inheritedMatrix.GetSlot(0);
    treeIndex = index;
    if (!IsHierarchyRoot(hierFlags)) {
        CMatrix tmp;
        CMatrix &matrix = tmp;
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();
        ((CHierObject *)parent->GetSubObject(parentIndex))->GetAttachPointMatrix(point, matrix);
        SetAttachPointMatrix(matrix);
        parent->AddObjectToTree(this, index, parentIndex);
    } else {
        attachPointMatrix.GetSlot(0);
    }
    attachOffset = offset;
    if (IsHierarchyRoot(hierFlags)) {
        subObjects[0] = this;
        csgVolume.Init(20, this);
    }
    touching.UseBuffer(touchingStorage, 32);
    for (int i = 1; i >= 0; --i)
        bulletDamage[i].minClass = -1;
}
