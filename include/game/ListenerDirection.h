// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#ifndef GAME_LISTENER_DIRECTION_H
#define GAME_LISTENER_DIRECTION_H
#include "CMatrix.h"

static inline void Difference(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline void RotateDirection(CVector3 &out, const CVector3 &v, const CMatrix &m) {
    out.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x;
    out.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y;
    out.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z;
}

#endif
