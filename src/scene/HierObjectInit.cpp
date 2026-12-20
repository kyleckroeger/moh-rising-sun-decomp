// AI-assisted partial reconstruction from GR8E69. See docs/SceneObjects.md.
#if defined(DECOMP_COMPARE)
#include "SceneObjects.h"
#include "CSGVolume.h"

void CHierObject::Init(CHierObject *parent, int index, int parentIndex, int point, CVector3 &offset) {
    CStaticObject::Init();
    root = parent;
    hierFlags.root = this == parent;
    nextSibling = 0;
    firstChild = 0;
    hierFlags.collided = 0;
    hierFlags.disabled = 0;
    if (hierFlags.root) {
        for (int i = 19; i >= 0; --i)
            subObjects[i] = 0;
    }
    inheritedMatrix.GetSlot(0);
    treeIndex = index;
    if (!hierFlags.root) {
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
    if (hierFlags.root) {
        subObjects[0] = this;
        ((CCSGVolume *)csgVolume)->Init(20, this);
    }
    AttachedList &list = touching;
    ISceneNode **storage = touchingStorage;
    if (list.ownsItems && list.items)
        DWI_free(list.items);
    list.items = storage;
    list.ownsItems = 0;
    list.capacity = 32;
    for (int i = 1; i >= 0; --i)
        bulletDamage[i].minClass = -1;
}
#endif
