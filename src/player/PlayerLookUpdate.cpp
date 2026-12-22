// AI-assisted GR8E69 reconstruction. See docs/research/player-lifecycle.md.
#include "PlayerMatrixInit.h"
#include "MatrixProduct.h"
#include "BasisRotation.h"
extern CVector3 g_CameraOffset;
extern "C" float sqrtf(float);
extern "C" float atan2f(float, float);
extern "C" float asinf(float);

static inline float MaxTime(float remaining, float step) {
    if (!(remaining >= step))
        remaining = step;
    return remaining;
}

// Component stores into a temporary, as in PeekLeftRight; helper names descriptive.
static inline void TransformPoint(CVector3 &out, const CMatrix &m, const CVector3 &v) {
    CVector3 r;
    r.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x + m.row[3].x;
    r.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y + m.row[3].y;
    r.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z + m.row[3].z;
    out = r;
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
    time -= dt;
    float fraction = dt / duration;
    CMatrix eyeStorage;
    CMatrix &eye = InitMatrix(eyeStorage);
    eye.BuildTrans(g_CameraOffset);
    RotatePitch(eye, pitch);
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
    TransformPoint(direction, inverse, target);
    Normalize(direction);
    float z = direction.z;
    direction.z = 0.0f;
    float length = sqrtf(direction.LengthSquaredXY());
    if (length != 0.0f) direction *= 1.0f / length;
    float angle = atan2f(direction.x, direction.y);
    float elevation = asinf(z);
    angle *= fraction;
    elevation *= fraction;
    yaw -= angle;
    pitch -= elevation;
}
