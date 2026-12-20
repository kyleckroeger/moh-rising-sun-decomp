// AI-assisted reconstruction from GR8E69. See docs/ParticleRecipes.md.
#include "profile.h"
#include "MeshParticle.h"
#include "StartupStorage.h"

#ifdef DECOMP_COMPARE
MeshParticleSystem::MeshParticleSystem() {
    // Each member matrix checks class initialization during construction.
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    centerW = 1.0f;
    new (StartupStorage(particles)) MeshParticleList;
}
#endif
