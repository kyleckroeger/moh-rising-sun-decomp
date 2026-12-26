// AI-assisted reconstruction from GR8E69; see docs/ParticleRecipes.md. What the files that use particle systems share.
#ifndef GAME_PARTICLE_RECIPE_H
#define GAME_PARTICLE_RECIPE_H
#include "ParticleSystem.h"

// Free function; the shared seed it advances is original external storage.
unsigned int IncrementSeed(unsigned int, int);
// Write only the independently established three-float CVector3 prefix.
inline void SetVectorPrefix(CVector3 &result, float x, float y, float z) {
    float *p = reinterpret_cast<float *>(&result);
    p[0] = x;
    p[1] = y;
    p[2] = z;
}
#endif
