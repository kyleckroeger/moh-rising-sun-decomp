// AI-assisted reconstruction from GR8E69. See docs/Weapons.md.
#include "CameraShake.h"
#include "BasisRotation.h"
#include "SceneNode.h"
extern int g_bInMultiplayerMode;
extern int g_NumPlayers;

static inline void ScaleRows(CMatrix &m, const CVector3 &scale) {
    m.row[0].x *= scale.x;
    m.row[0].y *= scale.y;
    m.row[0].z *= scale.z;
    m.row[1].x *= scale.x;
    m.row[1].y *= scale.y;
    m.row[1].z *= scale.z;
    m.row[2].x *= scale.x;
    m.row[2].y *= scale.y;
    m.row[2].z *= scale.z;
    m.row[3].x *= scale.x;
    m.row[3].y *= scale.y;
    m.row[3].z *= scale.z;
}

void CPlayerWeaponObject::UpdateWeaponTransforms() {
    ((ISceneNode *)player)->GetTMLocalToWorld(transform);
    CMatrix cameraStorage;
    CMatrix &camera = cameraStorage;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    camera = player->cameraMatrix;
    CMatrix::s_TempMat = transform;
    transform.Multiply(camera, CMatrix::s_TempMat);

    CMatrix local;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    CVector3 offset = field_340;
    offset.y += 1.0f;
    if (g_bInMultiplayerMode && g_NumPlayers > 2) {
        offset.x -= 0.008f;
        offset.z -= 0.06f;
    }
    local.BuildTrans(offset);
    RotatePitch(local, field_350.x + player->field_e58);
    RotateRoll(local, field_350.y);
    RotateYaw(local, field_350.z + player->field_e5c);
    ScaleRows(local, field_360);
    CMatrix::s_TempMat = transform;
    transform.Multiply(local, CMatrix::s_TempMat);

    flag31 = player->pathBits.bit27;
    int hasEmitter = GetBulletEmitterMatrix();
    int prior = flag28;
    prior |= hasEmitter != 0;
    flag28 = prior;
    CVector3 direction, position;
    ((ISceneNode *)&player->clip)->GetForward(direction);
    ((ISceneNode *)&player->clip)->GetPosition(position);
    weapon->position = position;
    weapon->direction = direction;
}
