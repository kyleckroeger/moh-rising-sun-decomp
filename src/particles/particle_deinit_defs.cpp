// AI-assisted GR8E69 reconstruction. See docs/research/particle-manager.md.
#include "profile.h"
#include <map>
#include "ParticleClock.h"
#include "ParticleRecipe.h"

extern _STL::map<unsigned int, CParticleDef *> g_particleDefs;

void CPSManager::DeInitDefs() {
    MeshParticleSystem::DeInit();
    _STL::map<unsigned int, CParticleDef *>::iterator it = g_particleDefs.begin(),
                                                      end = g_particleDefs.end();
    for (; it != end; ++it) {
        delete it->second;
        it->second = 0;
    }
    g_particleDefs.clear();
}
