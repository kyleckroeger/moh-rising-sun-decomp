// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneObjects.h"
#include "Weapon.h"
#include "BasisRotation.h"

extern int g_bInMultiplayerMode;
extern int g_bCoopMultiplayer;

static inline void CopyMatrix(CMatrix &out, const CMatrix &from) {
    out = from;
}

static inline void PreMultiply(CMatrix &matrix, const CMatrix &before) {
    CMatrix::s_TempMat = matrix;
    matrix.Multiply(before, CMatrix::s_TempMat);
}

void CSoldierObject::DrawMuzzleFlash(CDrawContext &context, CWeapon *weapon, bool mounted) {
    IMovingSceneNode *flash = (IMovingSceneNode *)weapon->muzzleFlash;
    if (!flash || (!weapon->GetMuzzleFlashStatus() && !mounted) || (((int)weapon->field_354 & 3) && !mounted))
        return;
    CMatrix storage;
    CMatrix &world = storage;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    if (!mounted) {
        world = ((CAnimObject *)this)->transform;
        PreMultiply(world, *attachSlots[emitterSlot].matrix);
        CMatrix emitter;
        CopyMatrix(emitter, emitterMatrix);
        RotateRoll(emitter, weapon->field_35c);
        PreMultiply(world, emitter);
        if (!g_bInMultiplayerMode && !g_bCoopMultiplayer) {
            CMatrix scale;
            if (!CMatrix::s_ClassInit)
                CMatrix::InitClass();
            scale.BuildScale(weapon->field_364);
            PreMultiply(world, scale);
        }
    } else {
        typedef CAttachableObject::AttachMesh AttachMesh;
        AttachMesh *mesh = *(AttachMesh **)mountedGun->model;
        int count = mesh->nodeCount;
        AttachMesh::Node *node = mesh->nodes;
        world = mountedGun->transform;
        for (int i = 0; i < count; ++i, ++node) {
            if (node->id == 0xe6e804d5) {
                PreMultiply(storage, node->matrix);
                break;
            }
        }
        RotateRoll(storage, weapon->field_35c);
    }
    flash->SetTMLocalToWorld(storage);
    flash->Draw(context);
}
