// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "Weapon.h"
#include "MathFun.h"
#include "SceneObjectDraw.h"

static inline void RotateFlash(CMatrix &local, const CVector3 &axis, float angle) {
    CMatrix storage;
    CMatrix &rotation = storage;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    CVector3 origin = local.GetPos();
    local.SetPos(CVector3(0.0f, 0.0f, 0.0f));
    rotation.BuildRot(axis, angle);
    CMatrix::s_TempMat = local;
    local.Multiply(rotation, CMatrix::s_TempMat);
    local.SetPos(origin);
}

static inline void ScaleRows(CMatrix &m, float scale) {
    m.row[0].x *= scale;
    m.row[0].y *= scale;
    m.row[0].z *= scale;
    m.row[1].x *= scale;
    m.row[1].y *= scale;
    m.row[1].z *= scale;
    m.row[2].x *= scale;
    m.row[2].y *= scale;
    m.row[2].z *= scale;
    m.row[3].x *= scale;
    m.row[3].y *= scale;
    m.row[3].z *= scale;
}

static inline CVector3 UpAxis() { return CVector3(0.0f, 1.0f, 0.0f); }

static inline void ResetMatrix(CMatrix &m) { m.GetSlot(0); }

void CTankObject::Draw(CDrawContext &context) {
    CHierObject::Draw(context);
    for (int i = 0; i < 8; ++i) {
        int slot = weaponSlots[i];
        if (slot < 0 || slot >= 3 || !weapons[slot])
            continue;
        IMovingSceneNode *flash = (IMovingSceneNode *)weapons[slot]->muzzleFlash;
        if (!flash || !weapons[slot]->GetMuzzleFlashStatus() || ((int)weapons[slot]->field_354 & 3))
            continue;
        CMatrix storage;
        CMatrix &world = storage;
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();
        world.GetSlot(0);
        CMatrix attach;
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();
        ResetMatrix(attach);
        float angle = MathFunRandomReal(0.0f, 6.28f);
        CHierObject *sub = (CHierObject *)GetSubObject(i);
        if (!sub)
            continue;
        world = sub->transform;
        sub->GetAttachPointMatrix(0xe6e804d5, attach);
        PreMultiply(world, attach);
        {
            const CVector3 &axis = UpAxis();
            RotateFlash(world, axis, -angle);
        }
        if (weapons[slot]->crc == 0x2b31aa85) {
            CMatrix scale;
            if (!CMatrix::s_ClassInit)
                CMatrix::InitClass();
            scale.GetSlot(0);
            ScaleRows(scale, 3.0f);
            PreMultiply(world, scale);
        }
        flash->SetTMLocalToWorld(storage);
        flash->Draw(context);
    }
}
