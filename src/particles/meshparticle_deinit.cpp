// AI-assisted reconstruction from GR8E69. See docs/ParticleRecipes.md.
#include "ParticleRecipe.h"

void MeshParticleSystem::DeInit() {
    MeshParticlePoolNode *next;
    for (MeshParticlePoolNode *node = g_meshParticleSystemList.active; node; node = next) {
        MeshParticleSystem *system = (MeshParticleSystem *)node->object;
        next = node->next;
        if (system->flags.running)
            system->Destroy();
    }
    MeshParticleSystemList &pool = g_meshParticleSystemList;
    DWI_free(pool.storage);
    pool.storage = 0;
    pool.capacity = 0;
    pool.count = 0;
    pool.active = 0;
    pool.free = 0;
}
