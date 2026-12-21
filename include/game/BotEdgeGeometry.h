// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#ifndef GAME_BOT_EDGE_GEOMETRY_H
#define GAME_BOT_EDGE_GEOMETRY_H
#include "BotArea.h"

static inline void Point(CVector3 &out, int vertex) {
    out.Set(g_pAreaVertices[vertex].x, g_pAreaVertices[vertex].y, g_pAreaVertices[vertex].z);
}

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline void Add(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z + b.z;
}

#endif
