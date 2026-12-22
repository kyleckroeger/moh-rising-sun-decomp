// Adapted from kyleckroeger/moh-frontline-decomp (CC0). See docs/research/frontline-player.md.
#include "PlayerFacing.h"
#include "Camera.h"
#include "CollisionConstraints.h"
#include "MatrixProduct.h"

extern int g_bInMultiplayerMode;
extern int g_bCoopMultiplayer;
extern float g_MPAnimMeshZOffset;

// Descriptive helpers for the component writes.
static inline void Raise(CVector3 &position, float offset) { position.z += offset; }

static inline void Scale(CVector3 &out, const CVector3 &v, float scale) {
    out.x = v.x * scale;
    out.y = v.y * scale;
    out.z = v.z * scale;
}

static inline void CopyMatrix(CMatrix &to, const CMatrix &from) { to = from; }

void CPlayerObject::AttemptUpdate(float dt) {
    if (g_bInMultiplayerMode || g_bCoopMultiplayer) {
        // The target prepares a temporary but does not submit it here.
        if (flags.headingOverride) {
            CVector3 position = localToWorld.GetPos();
            Raise(position, g_MPAnimMeshZOffset);
        } else {
            CMatrix tm;
            CopyMatrix(tm, localToWorld);
            tm.Translate(CVector3(0.0f, 0.0f, g_MPAnimMeshZOffset));
        }
    }
    flags.bit14 = 0;
    field_10c8 = dt;
    if (pathBits.meleeImmune) {
        AttemptUpdateFacing(dt);
    } else if (pathBits.mmgBlocked) {
        if (flags.pitchWhileMounted) {
            if (!pathBits.bit27)
                yaw += field_10b0;
            float yawAdjust = 0.0f;
            float pitchAdjust = 0.0f;
            localToWorld.BuildRotZ(yaw + field_288);
            localToWorld.SetPos(field_10a0);
            const CMatrix &eye = cameraMatrix;
            CMatrix tm;
            CopyMatrix(tm, localToWorld);
            CMatrix view;
            if (!CMatrix::s_ClassInit)
                CMatrix::InitClass();
            MultiplyRows(view.row, eye, tm);
            g_camera.CCamera::SetTMLocalToWorld(view);
            g_camera.CCamera::AttemptUpdate(1.0f);
            ((AimAdjust *)&targetFind)->UpdatePlayer(yawAdjust, pitchAdjust, g_camera);
            yaw -= yawAdjust;
            pitch -= pitchAdjust;
            if (!pathBits.bit27 && cameraPitchUnhinged)
                pitch += field_10b4;
            AttemptUpdateFacing(dt);
            BuildPlayerView(*this);
            localToWorld.BuildRotZ(yaw + field_288);
            localToWorld.SetPos(field_10a0);
        }
    } else {
        if (pathBits.bit28 && !pathBits.peekAllowed && !pathBits.peeking) {
            velocity.z += dt * -0.002727675484f;
            if (!(velocity.z <= 0.3f))
                velocity.z = 0.3f;
            else if (!(velocity.z >= -0.3f))
                velocity.z = -0.3f;
        }
        CVector3 step;
        Scale(step, velocity, dt);
        AttemptUpdateFacing(dt);
        localToWorld.BuildRotZ(yaw + field_288);
        localToWorld.SetPos(position);
        localToWorld.Translate(step);
    }
    UpdateHeight(dt);
    ((ISceneNode *)this)->UpdateCollisionVolumes();
    CClsnConstraintsBase &contacts = *(CClsnConstraintsBase *)constraints;
    contacts.first.clear();
    pathFlags &= 0x1fffffff;
    contacts.second.clear();
    contacts.actors.clear();
    field_d40 = 0.0f;
}
