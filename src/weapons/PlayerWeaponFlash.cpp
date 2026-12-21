// AI-assisted partial reconstruction from GR8E69. See docs/Weapons.md.
#if defined(DECOMP_COMPARE)
#include "CameraShake.h"
#include "BasisRotation.h"
#include "MatrixProduct.h"
#include "SceneNode.h"
#include "ParticleClock.h"
#include "StringCRC.h"
float MathFunRandomReal(float, float);

static inline void InitMatrix(CMatrix &m) {
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    m.GetSlot(0);
}

void CPlayerWeaponObject::UpdateMuzzleFlash() {
    if (!weapon->GetMuzzleFlashStatus() || player->pathBits.noShells)
        return;
    field_39c = MathFunRandomReal(0.0f, 6.28f);
    float size = field_398;
    if (!muzzleFlash)
        return;

    CMatrix scale;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    scale.BuildScale(size);
    CMatrix local;
    InitMatrix(local);
    RotateRoll(local, field_39c);
    CMatrix::s_TempMat = local;
    local.Multiply(scale, CMatrix::s_TempMat);

    CMatrix world;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    MultiplyRows(world.row, local, jointMatrices[muzzleJoint]);
    scale.BuildScale(field_360);
    CMatrix::s_TempMat = world;
    world.Multiply(CMatrix::s_TempMat, scale);
    CMatrix::s_TempMat = world;
    world.Multiply(CMatrix::s_TempMat, transform);
    muzzleMatrix = world;

    unsigned int effect = field_3a0;
    if (!effect)
        effect = GetStringCRC("muzzle_puff");
    IMovingSceneNode *puff = (IMovingSceneNode *)CPSManager::Create(effect, true, (eParticleSystem)0);
    if (puff)
        puff->SetTMLocalToWorld(world);
}
#endif
