// AI-assisted GR8E69 reconstruction. See docs/research/player-lifecycle.md.
#ifdef DECOMP_COMPARE
#include "PlayerMatrixInit.h"
#include "MatrixProduct.h"
extern CVector3 g_CameraOffset;
extern "C" float sqrtf(float);
extern "C" float atan2f(float, float);
extern "C" float asinf(float);

static inline float MaxTime(float remaining, float step) {
    if (!(remaining >= step))
        remaining = step;
    return remaining;
}

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

void CPlayerObject::LookAtTarget::UpdatePlayer(const CMatrix &world, float &yaw, float &pitch, float dt) {
    if (!active || time <= 0.0f)
        return;
    float duration = MaxTime(time, dt);
    float fraction = dt / duration;
    time -= dt;
    CMatrix eyeStorage;
    CMatrix &eye = InitMatrix(eyeStorage);
    eye.BuildTrans(g_CameraOffset);
    RotatePlayerView(eye, CVector3(1.0f, 0.0f, 0.0f), -pitch);
    CMatrix view;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    MultiplyRows(view.row, eye, world);
    bool tracking = true;
    if (!subject) tracking = false;
    if (tracking)
        ((ISceneNode *)subject)->GetPosition(target);
    CMatrix inverse;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    inverse.FastInverse(view);
    inverse.Orthonormalize();

    CVector3 direction;
    const CMatrixRow *r = inverse.row;
    CVector3 local;
    local.Set(target.x * r[0].x + target.y * r[1].x + target.z * r[2].x + r[3].x,
              target.x * r[0].y + target.y * r[1].y + target.z * r[2].y + r[3].y,
              target.x * r[0].z + target.y * r[1].z + target.z * r[2].z + r[3].z);
    direction = local;
    Normalize(direction);
    float z = direction.z;
    direction.z = 0.0f;
    float length = sqrtf(direction.LengthSquaredXY());
    if (length != 0.0f) direction *= 1.0f / length;
    float angle = atan2f(direction.x, direction.y);
    float elevation = asinf(z);
    yaw -= angle * fraction;
    pitch -= elevation * fraction;
}
#endif
