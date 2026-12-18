// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#if defined(DECOMP_COMPARE)
#include "AIBot.h"
#include "AIFilterGlobal.h"
extern "C" float sqrtf(float);
extern "C" float cosf(float);

static inline void NormalizeVector(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline CVector3 Cross(const CVector3 &a, const CVector3 &b) {
    return CVector3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

struct VisionOffset {
    float side, height;
};

int CBotObject::IsObjectInBotFieldOfView(const CVector3 &point, float range, float angle,
                                       bool isCrouching, bool wasVisible) {
    CVector3 direction, eye, raised;
    if (!aiObject->IsObjectInVisionDistance(point, range))
        return 0;
    ((CAIObjectInterface *)aiObject)->GetLookDirection(direction, eye);
    direction = lookDirection;
    if (fireBlockState == 5)
        eye += CVector3(direction.x * 2.0f, direction.y * 2.0f, direction.z * 2.0f);
    raised.Set(point.x, point.y, point.z + 0.8f);
    CVector3 toPoint = raised;
    toPoint -= eye;
    NormalizeVector(toPoint);
    NormalizeVector(direction);
    float dot = toPoint.x * direction.x + toPoint.y * direction.y;
    dot += toPoint.z * direction.z;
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
        right = Cross(toPoint, CVector3(0.0f, 0.0f, 1.0f));
        const VisionOffset &offset = isCrouching ? VisionCycle_Crouching[visionIndex] :
                                                 VisionCycle_Standing[visionIndex];
        for (unsigned int i = 0; i < 4; ++i) {
            raised = point;
            raised.z += offset.height;
            if (offset.side != 0.0f)
                raised += CVector3(right.x * offset.side, right.y * offset.side, right.z * offset.side);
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
        float *start = isCrouching ? crouched : standing;
        float *end = start + 2;
        while (start < end) {
            raised = point;
            raised.z += *start++;
            if (!CAIFilterGlobal::CheckVisionLineToEnvironment(eye, raised, (ISceneNode *)this, 0))
                return 1;
        }
    }
    return 0;
}
#endif
