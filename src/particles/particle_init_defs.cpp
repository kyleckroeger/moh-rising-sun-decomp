// AI-assisted GR8E69 reconstruction. See docs/research/particle-manager.md.
#include "profile.h"
#include <map>
#include "ParticleClock.h"
#include "ParticleRecipe.h"

extern _STL::map<unsigned int, CParticleDef *> g_particleDefs;

enum TLTResourceID { ProceduralRecipe = 18, MeshRecipe = 19 };
LevelFileContentsStruct_ *TLT_FindNextResourceByType(TLTResourceID, LevelFileContentsStruct_ *);
extern "C" void *DWI_alloc(const char *, unsigned int, int);

inline void *operator new(unsigned int size, const char *label) {
    return DWI_alloc(label, size, 1024);
}

int CPSManager::InitDefs() {
    for (LevelFileContentsStruct_ *file = TLT_FindNextResourceByType(ProceduralRecipe, 0); file;
         file = TLT_FindNextResourceByType(ProceduralRecipe, file)) {
        CParticleDef *definition = new ("source/gfx/particlesystemmanager.cpp:259") CProcParticleDef;
        definition->Init(file);
        unsigned int crc = definition->Crc();
        if (g_particleDefs.find(crc) == g_particleDefs.end()) {
            g_particleDefs[crc] = definition;
        } else {
            delete definition;
        }
    }
    for (LevelFileContentsStruct_ *file = TLT_FindNextResourceByType(MeshRecipe, 0); file;
         file = TLT_FindNextResourceByType(MeshRecipe, file)) {
        CParticleDef *definition = new ("source/gfx/particlesystemmanager.cpp:277") CMeshParticleDef;
        definition->Init(file);
        unsigned int crc = definition->Crc();
        if (g_particleDefs.find(crc) == g_particleDefs.end()) {
            g_particleDefs[crc] = definition;
        } else {
            delete definition;
        }
    }
    MeshParticleSystem::Init();
    return 1;
}
