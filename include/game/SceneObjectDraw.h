// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#ifndef GAME_SCENE_OBJECT_DRAW_H
#define GAME_SCENE_OBJECT_DRAW_H
#include "DrawContext.h"
#include "SceneObjects.h"

static inline void Transform(CVector3 &out, const CMatrix &m, const CVector3 &p) {
    CVector3 r;
    r.x = p.x * m.row[0].x + p.y * m.row[1].x + p.z * m.row[2].x + m.row[3].x;
    r.y = p.x * m.row[0].y + p.y * m.row[1].y + p.z * m.row[2].y + m.row[3].y;
    r.z = p.x * m.row[0].z + p.y * m.row[1].z + p.z * m.row[2].z + m.row[3].z;
    out = r;
}

static inline void CopyMatrix(CMatrix &to, const CMatrix &from) { to = from; }

static inline void PostMultiply(CMatrix &m, const CMatrix &o) {
    CMatrix::s_TempMat = m;
    m.Multiply(CMatrix::s_TempMat, o);
}

static inline void PreMultiply(CMatrix &m, const CMatrix &o) {
    CMatrix::s_TempMat = m;
    m.Multiply(o, CMatrix::s_TempMat);
}

#endif
