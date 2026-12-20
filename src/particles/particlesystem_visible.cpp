// AI-assisted adaptation of kyleckroeger and contributors' CC0 Frontline
// particlesystem_visible.cpp. GR8E69 differences in docs/research/particle-drawing.md.
#include "ParticleRecipe.h"
#include "BoxSetters.h"
#include "Camera.h"
#include "DrawContext.h"
#include "CollisionMath.h"

#ifdef DECOMP_COMPARE
static inline float PlaneDistance(const CPlane &plane, const CVector3 &point) {
    return CollisionDot(plane.normal, point) - plane.distance;
}
static inline void ScaleAxis(CVector3 &dest, CVector3 axis, float size) {
    CollisionScale(dest, axis, size);
}
static inline int IsBoxVisible(const CVolBox &box, CDrawContext &context) {
    CVector3 a0, a1, a2;
    float x = box.halfSize[0], y = box.halfSize[1], z = box.halfSize[2];
    ScaleAxis(a0, box.axisX, x);
    ScaleAxis(a1, box.axisY, y);
    ScaleAxis(a2, box.axisZ, z);
    const CPlane *plane = context.sceneCamera->frustum.planes;
    CVector3 c = box.center;
    for (int i = 0; i < 6; ++i, ++plane) {
        float r = (float)fabs(CollisionDot(a0, plane->normal))
                + (float)fabs(CollisionDot(a1, plane->normal))
                + (float)fabs(CollisionDot(a2, plane->normal));
        if (PlaneDistance(*plane, c) > r)
            return 0;
    }
    return 1;
}

int CParticleSystem::IsVisible(CDrawContext &context) const {
    if (!flags.unknown_31)
        return 0;
    CVolBox box;
    CMatrix localToWorld;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    GetLocalToWorld(localToWorld);
    box.SetBasis(CVector3(1, 0, 0), CVector3(0, 1, 0), CVector3(0, 0, 1));
    box.SetCorners(vector40, vector50);
    box.TransformedCopy(box, localToWorld);
    return IsBoxVisible(box, context);
}
#endif
