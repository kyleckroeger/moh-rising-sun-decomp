// AI-assisted reconstruction from GR8E69. See docs/research/script-firing.md.
#include "Camera.h"
#include "DrawContext.h"

extern "C" double fabs(double);

// Projection retains clip-space w. CVector3 assignment would reset the
// temporary's fourth word to one and leave the destination's unchanged.
struct ClipPoint {
    float x, y, z, w;
    ClipPoint() {}
    ClipPoint(const ClipPoint &p) : x(p.x), y(p.y), z(p.z), w(p.w) {}
    ClipPoint operator=(const ClipPoint &p) {
        x = p.x;
        y = p.y;
        z = p.z;
        w = p.w;
        return *this;
    }
};

static inline void ProjectPoint(ClipPoint &out, const CVector3 &p, const CMatrix &m) {
    out.x = p.x * m.row[0].x + p.y * m.row[1].x + p.z * m.row[2].x + m.row[3].x;
    out.y = p.x * m.row[0].y + p.y * m.row[1].y + p.z * m.row[2].y + m.row[3].y;
    out.z = p.x * m.row[0].z + p.y * m.row[1].z + p.z * m.row[2].z + m.row[3].z;
    out.w = p.x * m.row[0].w + p.y * m.row[1].w + p.z * m.row[2].w + m.row[3].w;
}

static inline void ClearPoint(float *out) {
    out[0] = 0.0f;
    out[1] = 0.0f;
}

int CCamera::IsPointVisible(const CVector3 &point, CDrawContext &context) const {
    if (!worldToClipValid)
        const_cast<CCamera *>(this)->UpdateWorldToClip();
    ClipPoint p;
    ClipPoint transformed;
    ProjectPoint(transformed, point, worldToClip);
    p = transformed;
    float limit = (float)fabs(p.w);
    unsigned int code = p.x > limit;
    if (!(p.x >= -limit))
        code |= 2;
    if (!(p.y <= limit))
        code |= 4;
    if (!(p.y >= -limit))
        code |= 8;
    if (!(p.z <= limit))
        code |= 16;
    if (!(p.z >= -limit))
        code |= 32;
    context.clipFlags = code & 63;
    context.screenLow[0] = 0.0f;
    context.screenLow[1] = 0.0f;
    ClearPoint(context.screenHigh);
    return !context.clipFlags;
}
