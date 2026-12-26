// AI-assisted partial reconstruction from GR8E69. See docs/Weapons.md.
#include "CameraShake.h"
#include "BasisRotation.h"
#include "MatrixProduct.h"
#include "SceneNode.h"
#include "ParticleClock.h"
#include "StringCRC.h"
float MathFunRandomReal(float, float);

// Descriptive helpers; the first matrix keeps the reference its inline initialization returns.
static inline CMatrix &InitMatrixReference(CMatrix &matrix) {
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    return matrix;
}

static inline void PostMultiply(CMatrix &a, const CMatrix &b) {
    CMatrix::s_TempMat = a;
    a.Multiply(CMatrix::s_TempMat, b);
}

static inline void PreMultiply(CMatrix &a, const CMatrix &b) {
    CMatrix::s_TempMat = a;
    a.Multiply(b, CMatrix::s_TempMat);
}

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

    CMatrix scaleStorage;
    CMatrix &scale = InitMatrixReference(scaleStorage);
    scale.BuildScale(size);
    CMatrix local;
    InitMatrix(local);
    RotateRoll(local, field_39c);
    PreMultiply(local, scale);

    CMatrix world;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    MultiplyRows(world.row, local, JointMatrices()[muzzleJoint]);
    scale.BuildScale(field_360);
    PostMultiply(world, scale);
    PostMultiply(world, transform);
    muzzleMatrix = world;

    unsigned int effect = field_3a0;
    if (!effect)
        effect = GetStringCRC("muzzle_puff");
    IMovingSceneNode *puff = (IMovingSceneNode *)CPSManager::Create(effect, true, (eParticleSystem)0);
    if (puff)
        puff->SetTMLocalToWorld(world);
}
