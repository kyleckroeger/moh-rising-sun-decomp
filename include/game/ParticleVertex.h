// AI-assisted GR8E69 reconstruction. See docs/research/particle-drawing.md.
#ifndef GAME_PARTICLE_VERTEX_H
#define GAME_PARTICLE_VERTEX_H
#include "CVector3.h"

struct ParticleVertex {
    CVector3 position;
    float u, v;
    unsigned char unknown18[8];
};
typedef char ParticleVertexStride[sizeof(ParticleVertex) == 32 ? 1 : -1];
extern ParticleVertex particleVertices[4] asm("_15CParticleSystem.m_PVerts");
#endif
