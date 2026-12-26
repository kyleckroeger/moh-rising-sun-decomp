// AI-assisted reconstruction from GR8E69; see docs/PlayerObject.md.
#include "CameraShake.h"
#include "SceneObjects.h"
#include "Bullet.h"
#include "Sphere.h"
#include "AnimatedVolume.h"
extern int g_bInMultiplayerMode;
static inline void CopyMatrix(CMatrix &to, const CMatrix &from) { to = from; }
static inline void SetScaled(CVector3 &r, const CVector3 &v, float s) {
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
}
static inline void SetLerp(CVector3 &r, const CVector3 &a, const CVector3 &b, float t) {
    float ax = a.x, ay = a.y, az = a.z;
    r.x = (b.x - ax) * t + ax;
    r.y = (b.y - ay) * t + ay;
    r.z = (b.z - az) * t + az;
}
static inline void PostMultiply(CMatrix &m, const CMatrix &o) {
    CMatrix::s_TempMat = m;
    m.Multiply(CMatrix::s_TempMat, o);
}
void CAnimatedPlayer::BeginUpdate(float dt) {
    CAnimObject::BeginUpdate(dt);
    previousPosition = transform.GetPos();
    yawCopy = yaw;
    CMatrix bone;
    CopyMatrix(bone, JointMatrices()[1]);
    committedRotation.SetFromMatrix(bone);
    committedOffset = bone.GetPos();
    velocity.Zero();
}
void CAnimatedPlayer::AttemptUpdate(float dt) {
    CAnimObject::AttemptUpdate(dt);
    CVector3 move;
    SetScaled(move, velocity, dt);
    CMatrix bone;
    CopyMatrix(bone, JointMatrices()[1]);
    CQuaternion rotation;
    rotation.SetFromMatrix(bone);
    CVector3 position = bone.GetPos();
    SetLerp(pendingOffset, committedOffset, position, dt);
    pendingRotation.Slerp(rotation, committedRotation, dt);
    pendingRotation.GetMatrix(bone);
    bone.SetPos(pendingOffset);
    if (!attached) {
        float angle = 0.0f;
        yaw = angle;
        transform.BuildRotZ(angle);
        transform.SetPos(previousPosition);
        transform.Translate(move);
    } else if (attachedToLocation) {
        transform = attachLocation;
    }
    if (localVolumeType0) {
        PostMultiply(bone, transform);
        {
            CVector3 origin(0.0f, 0.0f, 0.0f);
            animatedVolume->center = origin;
        }
        worldVolumeType0->TransformedCopy(*localVolumeType0, bone);
        CVector3 minimum, maximum;
        worldVolumeType0->GetExtents(minimum, maximum);
        extentMinX->value = minimum.x;
        extentMinY->value = minimum.y;
        extentMaxX->value = maximum.x;
        extentMaxY->value = maximum.y;
    } else {
        CVector3 location;
        GetPosition(location);
        extentMinX->value = location.x;
        extentMinY->value = location.y;
        extentMaxX->value = location.x;
        extentMaxY->value = location.y;
    }
    onGround = 0;
    constraints.first.clear();
    constraints.second.clear();
    constraints.actors.clear();
    CWeapon *current = player->GetCurrentWeapon();
    if (player->flags.headingOverride) shadow.enabled = 0;
    else shadow.enabled = 1;
    if (current) {
        int slot = currentWeaponSlot;
        if (weapons[slot]) {
            if (player->flags.headingOverride) {
                weapons[slot]->muzzleFlashStatus = 0;
                if (!g_bInMultiplayerMode) ((ISceneNode *)weapons[currentWeaponSlot])->SetDrawEnabled(false);
            } else {
                weapons[slot]->muzzleFlashStatus = current->GetMuzzleFlashStatus();
            }
        }
    }
}
