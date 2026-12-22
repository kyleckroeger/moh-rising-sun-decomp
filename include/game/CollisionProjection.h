#ifndef GAME_COLLISION_PROJECTION_H
#define GAME_COLLISION_PROJECTION_H
#include "CMatrix.h"
#include "CVector3.h"
// Clip space keeps its own w. CVector3 would reset it to one in the copies (compare src/camera/point_visible.cpp).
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
// Both transforms build the point in a temporary and assign it. Names inferred.
static inline void CollisionViewPoint(CVector3 &out, const CMatrix &m, const CVector3 &p) {
    CVector3 r;
    r.x = p.x * m.row[0].x + p.y * m.row[1].x + p.z * m.row[2].x + m.row[3].x;
    r.y = p.x * m.row[0].y + p.y * m.row[1].y + p.z * m.row[2].y + m.row[3].y;
    r.z = p.x * m.row[0].z + p.y * m.row[1].z + p.z * m.row[2].z + m.row[3].z;
    out = r;
}
static inline void CollisionClipPoint(ClipPoint &out, const CMatrix &m, const CVector3 &p) {
    ClipPoint r;
    r.x = p.x * m.row[0].x + p.y * m.row[1].x + p.z * m.row[2].x + m.row[3].x;
    r.y = p.x * m.row[0].y + p.y * m.row[1].y + p.z * m.row[2].y + m.row[3].y;
    r.z = p.x * m.row[0].z + p.y * m.row[1].z + p.z * m.row[2].z + m.row[3].z;
    r.w = p.x * m.row[0].w + p.y * m.row[1].w + p.z * m.row[2].w + m.row[3].w;
    out = r;
}
#endif
