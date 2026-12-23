// Codex-assisted adaptation from Frontline src/game/compartment.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#include "Compartment.h"
#include "Frustum.h"

extern CFrustum *g_pFrustum;

// GR8E69 stores this box as packed XYZ triples after a three-word prefix.
struct CompartmentBounds {
    float half[3];
    float right[3];
    float front[3];
    float up[3];
    float center[3];
};

class CPTHeader {
  public:
    unsigned char unknown[0x4c];
    struct BoxRecord {
        unsigned int prefix[3];
        CompartmentBounds box;
    } *bounds;
};

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float d = a.x * b.x;
    d += a.y * b.y;
    d += a.z * b.z;
    return d;
}

static inline int Outside(const CompartmentBounds &bounds, unsigned int mask, unsigned int *intersecting) {
    *intersecting = 0;
    if (!g_pFrustum)
        return 1;
    CVector3 half(bounds.half[0], bounds.half[1], bounds.half[2]);
    CVector3 axisX(bounds.right[0], bounds.right[1], bounds.right[2]);
    CVector3 axisY(bounds.front[0], bounds.front[1], bounds.front[2]);
    CVector3 axisZ(bounds.up[0], bounds.up[1], bounds.up[2]);
    CVector3 center(bounds.center[0], bounds.center[1], bounds.center[2]);
    const CPlane *plane = g_pFrustum->planes;
    for (int i = 0; i < 10; ++plane, ++i) {
        unsigned int bit = 1U << i;
        if (mask & bit) {
            CVector3 projected;
            float x = Dot(axisX, plane->normal);
            float y = Dot(axisY, plane->normal);
            float z = Dot(axisZ, plane->normal);
            projected.x = __builtin_fabsf(x);
            projected.y = __builtin_fabsf(y);
            projected.z = __builtin_fabsf(z);
            float reach = projected.x * half.x;
            reach += projected.y * half.y;
            reach += projected.z * half.z;
            float distance = Dot(plane->normal, center) - plane->distance;
            if (distance > reach)
                return 1;
            if (!(distance < -reach))
                *intersecting |= bit;
        }
    }
    return 0;
}

int CCompartment::IsVisible(CDrawContext &) const {
    unsigned int intersecting;
    return !Outside(primerTable->bounds->box, 0x3ff, &intersecting);
}
