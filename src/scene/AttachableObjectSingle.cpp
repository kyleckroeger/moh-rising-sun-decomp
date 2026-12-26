// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneObjects.h"
#include "CameraShake.h"
#include "MatrixProduct.h"
#include "ScriptRuntime.h"

static inline void SetPosition(CPlayerObject *player, const CVector3 &position) {
    player->field_10a0 = position;
}

static inline void SetAngles(CPlayerObject *player, float pitch, float roll) {
    player->field_10b4 = pitch;
    *(float *)player->unknown_10b8 = roll;
}

static inline void ApplyMount(CMatrix &world, const CMatrix &mount) {
    CMatrix::s_TempMat = world;
    world.Multiply(mount, CMatrix::s_TempMat);
}

void CAttachableObject::UpdateSingleAttachedObject(int index) {
    CMatrix storage;
    CMatrix &world = storage;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    if (childQueueIdentity[index] != ((BSObject *)children[index]->GetScriptObject())->queueIdentity) {
        children[index] = 0;
        return;
    }
    world = transform;
    ApplyMount(world, childMatrices[index]);
    switch (childTypes[index]) {
    case 1:
        ((IMovingSceneNode *)children[index]->AsStaticObject())->SetTMLocalToWorld(world);
        break;
    case 2:
        ((IMovingSceneNode *)children[index]->AsAnimObject())->SetTMLocalToWorld(world);
        break;
    case 3:
        if (children[index]->AsPlayerObject()->flags.pitchWhileMounted) {
            CMatrix inverse;
            if (!CMatrix::s_ClassInit)
                CMatrix::InitClass();
            inverse.FastInverse(mountBase);
            CMatrix delta;
            if (!CMatrix::s_ClassInit)
                CMatrix::InitClass();
            MultiplyRows(delta.row, transform, inverse);
            float x, y, z;
            delta.ToEulerXYZ(x, y, z);
            CPlayerObject *rider = children[index]->AsPlayerObject();
            ::SetPosition(rider, world.GetPos());
            children[index]->AsPlayerObject()->field_10b0 = z;
            CPlayerObject *player = children[index]->AsPlayerObject();
            SetAngles(player, y, x);
        } else {
            ((IMovingSceneNode *)children[index]->AsPlayerObject())->SetTMLocalToWorld(world);
        }
        break;
    }
}
