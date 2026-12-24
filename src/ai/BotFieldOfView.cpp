// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "AIFilterGlobal.h"
extern "C" float sqrtf(float);
extern "C" float cosf(float);

static inline void NormalizeVector(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

struct VisionOffset {
    float side, height;
};

static inline bool ClearSight(const CVector3 &eye, const CVector3 &point, CBotObject *owner) {
    return !CAIFilterGlobal::CheckVisionLineToEnvironment(eye, point, (ISceneNode *)owner, 0);
}

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float d = a.x * b.x;
    d += a.y * b.y;
    d += a.z * b.z;
    return d;
}

static inline void Cross(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    CVector3 tmp;
    tmp.Set(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
    out.Set(tmp.x, tmp.y, tmp.z);
}

int CBotObject::IsObjectInBotFieldOfView(const CVector3 &point, float range, float angle,
                                       bool isCrouching, bool wasVisible) {
    CVector3 direction, eye, raised;
    if (!aiObject->IsObjectInVisionDistance(point, range))
        return 0;
    ((CAIObjectInterface *)aiObject)->GetLookDirection(direction, eye);
    direction = lookDirection;
    if (fireBlockState == 5) {
        const CVector3 &dir = direction;
        CVector3 offset;
        offset.x = dir.x * 2.0f;
        offset.y = dir.y * 2.0f;
        offset.z = dir.z * 2.0f;
        eye += offset;
    }
    raised.Set(point.x, point.y, point.z + 0.8f);
    CVector3 toPoint = raised;
    toPoint -= eye;
    NormalizeVector(toPoint);
    NormalizeVector(direction);
    float dot = Dot(toPoint, direction);
    if (dot < cosf(angle))
        return 0;
    static int bBotVision = 1;
    if (bBotVision) {
        static VisionOffset VisionCycle_Standing[] = {
            {0.0f, 1.2f}, {0.0f, 0.1f}, {0.15f, 0.8f}, {-0.15f, 0.8f}
        };
        static VisionOffset VisionCycle_Crouching[] = {
            {0.0f, 0.8f}, {0.0f, 0.1f}, {0.15f, 0.5f}, {-0.15f, 0.5f}
        };
        CVector3 right;
        CVector3 up(0.0f, 0.0f, 1.0f);
        Cross(right, toPoint, up);
        const VisionOffset &offset = isCrouching ? VisionCycle_Crouching[visionIndex] :
                                                 VisionCycle_Standing[visionIndex];
        for (unsigned int i = 0; i < 4; ++i) {
            raised = point;
            raised.z += offset.height;
            if (offset.side != 0.0f) {
                CVector3 shift;
                shift.Set(right.x * offset.side, right.y * offset.side, right.z * offset.side);
                raised += shift;
            }
            if (!CAIFilterGlobal::CheckVisionLineToEnvironment(eye, raised, (ISceneNode *)this, 0))
                return 1;
            if (++visionIndex > 3)
                visionIndex = 0;
            if (!wasVisible)
                return 0;
        }
    } else {
        float standing[2] = {0.8f, 1.2f};
        float crouched[2] = {0.8f, 0.1f};
        int count = sizeof(standing) / sizeof(standing[0]);
        float *start = isCrouching ? crouched : standing;
        for (int i = 0; i < count; ++i) {
            CVector3 &origin = eye;
            raised = point;
            raised.z += start[i];
            if (ClearSight(origin, raised, this))
                return 1;
        }
    }
    return 0;
}
