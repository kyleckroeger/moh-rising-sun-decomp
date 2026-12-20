// AI-assisted reconstruction from GR8E69. See docs/Bullets.md.
#ifdef DECOMP_COMPARE
#include "Bullet.h"
#include "Fiber.h"
#include "DrawContext.h"
#include "EAGLDraw.h"
extern "C" float sqrtf(float);
extern EAGL::DrawTextured *g_pTracerRenderer;
extern EAGL::Colour g_TracerColor;

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f) v *= 1.0f / length;
}
static inline void SetCross(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    CVector3 r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    out.x = r.x;
    out.y = r.y;
    out.z = r.z;
}
static inline void SetDiff(CVector3 &r, const CVector3 &a, const CVector3 &b) {
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
}

static inline void SetSum(CVector3 &r, const CVector3 &a, const CVector3 &b) {
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
}
static inline void Scale(CVector3 &r, const CVector3 &a, float k) {
    r.x = a.x * k;
    r.y = a.y * k;
    r.z = a.z * k;
}
struct TracerPoint { COORD3 pos; float w; };
struct TracerUV { COORD2 uv; float z, w; };

static inline void Copy(TracerPoint &c, const CVector3 &v) {
    c.pos.x = v.x;
    c.pos.y = v.y;
    c.pos.z = v.z;
    c.w = 1.0f;
}
// Original file-local arrays and the second guard in projectilebullet.cpp.
// The first guard belongs to InitClass's TAR.
extern CVector3 v[4] __asm__("v.7445");
extern int verticesReady __asm__("_.tmp_1.7446");
extern TracerPoint c[4] __asm__("c.7447");


void CProjectileBullet::ExecuteDraw(CDrawContext &context, void **params) {
    CProjectileBullet *bullet = (CProjectileBullet *)params[0];
    CVector3 cameraDirection;
    CVector3 &forward = cameraDirection;
    CVector3 right, dir, start, end;
    if (!bullet || !context.sceneCamera || bullet->properties->width == 0.0f)
        return;
    ((ISceneNode *)context.sceneCamera)->GetForward(forward);
    CVolFiber *fiber = (CVolFiber *)bullet->worldVolume;
    start = fiber->GetStart();
    end = fiber->GetEnd();
    SetDiff(dir, end, start);
    if (bullet->flags.drawForward) {
        start.Set(end.x, end.y, end.z);
        end += dir;
    }
    float length = sqrtf(dir.LengthSquared());
    if (length < 0.01f)
        return;
    dir *= 1.0f / length;
    float span = bullet->speed * 0.8f;
    float offset = span * bullet->field_100;
    float distance, begin;
    if (!(span + offset >= length)) {
        distance = span;
        begin = offset;
    } else {
        distance = length * (1.0f - bullet->field_100);
        begin = length * bullet->field_100;
    }
    CVector3 shift, along;
    Scale(shift, dir, begin);
    start += shift;
    Scale(along, dir, distance);
    SetSum(end, start, along);
    SetCross(right, forward, dir);
    if (!(right.LengthSquared() <= 0.001f)) {
        Normalize(right);
    } else {
        CVector3 up;
        ((ISceneNode *)context.sceneCamera)->GetUpward(up);
        SetCross(right, dir, up);
    }
    float width = bullet->properties->width * 0.15f;
    CVector3 depth;
    SetCross(depth, right, dir);
    Normalize(depth);
    right *= width;
    depth *= width * 0.25f;

    if (!verticesReady) {
        for (CVector3 *vertex = v; vertex != v + 4; ++vertex)
            vertex->w = 1.0f;
        verticesReady = 1;
    }
    SetSum(v[0], start, right);
    v[0] -= depth;
    SetDiff(v[1], start, right);
    v[1] -= depth;
    SetSum(v[2], end, right);
    v[2] += depth;
    SetDiff(v[3], end, right);
    v[3] += depth;
    Copy(c[0], v[0]);
    Copy(c[1], v[1]);
    Copy(c[2], v[2]);
    Copy(c[3], v[3]);
    TracerUV uv[4] = {
        { {0, 0}, 1, 1 }, { {0, 1}, 1, 1 }, { {1, 0}, 1, 1 }, { {1, 1}, 1, 1 }
    };
    g_pTracerRenderer->Begin(EAGL::PRIMITIVE_TRIANGLE_STRIP);
    g_pTracerRenderer->AddVertex(c[0].pos, g_TracerColor, uv[0].uv);
    g_pTracerRenderer->AddVertex(c[1].pos, g_TracerColor, uv[1].uv);
    g_pTracerRenderer->AddVertex(c[2].pos, g_TracerColor, uv[2].uv);
    g_pTracerRenderer->AddVertex(c[3].pos, g_TracerColor, uv[3].uv);
    g_pTracerRenderer->End();
    g_pTracerRenderer->InternalFlush();
}
#endif
