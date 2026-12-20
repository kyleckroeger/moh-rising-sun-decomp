// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#ifndef GAME_SCENE_OBJECT_DRAW_H
#define GAME_SCENE_OBJECT_DRAW_H
#include "DrawContext.h"
#include "SceneObjects.h"

// The command a draw bin stores; only what this function writes is named.
struct DrawCommand {
    int sortKey;
    void *field_4;
    void *field_8;
    void *parameters[3]; // +0x0c, handed to the execute function
    int unknown_18;
    void (*execute)(CDrawContext &, void **);
};

struct DrawContextView {
    struct View {
        unsigned char unknown00[56];
        float nearClip; // +0x38
    };
    unsigned char unknown00[192];
    MATRIX4 *viewMatrix;
    unsigned char unknownc4[212 - 196];
    View *view;        // +0xd4
    unsigned char unknownd8[252 - 216];
    CSoldierObject *owner; // +0xfc during attached mesh drawing.
};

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
