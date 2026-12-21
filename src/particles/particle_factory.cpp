// AI-assisted GR8E69 reconstruction. See docs/research/particle-manager.md.
#include "profile.h"
#include <map>
#include "ParticleClock.h"
#include "ParticleRecipe.h"

extern _STL::map<unsigned int, CParticleDef *> g_particleDefs;

IParticleSystem *CPSManager::Create(unsigned int crc, bool addToScene, eParticleSystem type) {
    CParticleDef *definition = 0;
    if (g_particleDefs.find(crc) != g_particleDefs.end()) {
        definition = g_particleDefs[crc];
    }
    if (!definition) {
        return 0;
    }

    IParticleSystem *system = 0;
    switch (type) {
    default:
        system = 0;
        break;
    case eParticleSystemDefault:
        if (definition->AsProcDef()) {
            system = CParticleSystem::Create(definition);
        }
        if (!system && definition->AsMeshDef()) {
            system = MeshParticleSystem::Create(definition);
        }
        break;
    case eParticleSystemProcedural:
        system = CParticleSystem::Create(definition);
        break;
    case eParticleSystemMesh:
        system = MeshParticleSystem::Create(definition);
        break;
    case eParticleSystemNone:
        break;
    }
    if (system && addToScene) {
        g_scene.Add(*system, 0);
    }
    return system;
}
