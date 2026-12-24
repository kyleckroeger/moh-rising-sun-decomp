// AI-assisted reconstruction using CC0 Frontline references and GR8E69
// evidence. Provenance and validation:
// docs/research/collision-distance-traversal.md.

#include "Camera.h"
#include "CollisionMath.h"
#include "CollisionProjection.h"
#include "DrawContext.h"
#include "Sphere.h"

static inline float PlaneDistance(const CPlane &plane, const CVector3 &p) { return VisibilityDot(plane.normal, p) - plane.distance; }
// Read through an accessor, so the second use loads it again. Inferred.
static inline float VectorZ(const CVector3 &v) { return v.z; }
// One bit per frustum plane, in the plane array's order. Positions observed, names descriptive.
union SphereClipFlags {
    struct {
        unsigned int plane3 : 1, plane2 : 1, plane4 : 1, plane5 : 1, plane1 : 1, plane0 : 1, unused : 26;
    } bits;
    unsigned int all;
};
int CVolSphere::TestVisibility(CDrawContext &context) const {
    const CCamera &camera = *context.sceneCamera;
    CVector3 view, low, high;
    CollisionViewPoint(view, camera.worldToCamera, center);
    low.x = view.x - radius;
    low.y = view.y - radius;
    low.z = VectorZ(view);
    high.x = view.x + radius;
    high.y = view.y + radius;
    high.z = VectorZ(view);
    ClipPoint clipLow, clipHigh;
    CollisionClipPoint(clipLow, camera.cameraToClip, low);
    CollisionClipPoint(clipHigh, camera.cameraToClip, high);
    float inverse = 1.0f / clipLow.w;
    context.screenLow[0] = clipLow.x * inverse;
    context.screenLow[1] = clipLow.y * inverse;
    inverse = 1.0f / clipHigh.w;
    context.screenHigh[0] = clipHigh.x * inverse;
    context.screenHigh[1] = clipHigh.y * inverse;
    SphereClipFlags outside;
    outside.all = 0;
    SphereClipFlags &inside = *(SphereClipFlags *)&context.clipFlags;
    inside.all = 0;
    float d;
    d = PlaneDistance(camera.frustum.planes[0], center);
    outside.bits.plane0 = d - radius > 0.0f;
    inside.bits.plane0 = d + radius > 0.0f;
    d = PlaneDistance(camera.frustum.planes[1], center);
    outside.bits.plane1 = d - radius > 0.0f;
    inside.bits.plane1 = d + radius > 0.0f;
    d = PlaneDistance(camera.frustum.planes[2], center);
    outside.bits.plane2 = d - radius > 0.0f;
    inside.bits.plane2 = d + radius > 0.0f;
    d = PlaneDistance(camera.frustum.planes[3], center);
    outside.bits.plane3 = d - radius > 0.0f;
    inside.bits.plane3 = d + radius > 0.0f;
    d = PlaneDistance(camera.frustum.planes[4], center);
    outside.bits.plane4 = d - radius > 0.0f;
    inside.bits.plane4 = d + radius > 0.0f;
    d = PlaneDistance(camera.frustum.planes[5], center);
    outside.bits.plane5 = d - radius > 0.0f;
    inside.bits.plane5 = d + radius > 0.0f;
    return outside.all == 0;
}
