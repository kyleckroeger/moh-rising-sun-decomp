// AI-assisted reconstruction of source/gfx/particlesystemmanager.cpp; see docs/ParticleRecipes.md.
#pragma implementation "IParticleSystem.h"
#include "profile.h"
#include <map>
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "CRC.h"
#include "DwiContainers.h"
#include "DwiNew.h"
#include "ParticleClock.h"
#include "ParticleRecipe.h"
#include "MeshParticleSystem.h"
#include "TriggerObject.h"

typedef _STL::map<unsigned int, CParticleDef *> ParticleDefs;

// Stand-in. Proven: the name, and that it was an initialized global here, because the compiler names the startup
// function after the file's first one. Guessed: its type, and that it was empty, as the original shows no storage for it.
int g_particleTimers[] = {};

static CPSManager s_singleton;
static int s_bSingletonInitialized = 0;
static float g_numCurrentTicks = 0.0f;
ParticleDefs g_particleDefs;

static void DisplaySizes();

IParticleSystem::IParticleSystem() {}
IParticleSystem::~IParticleSystem() {}
void IParticleSystem::Init(CParticleDef *) {}
void IParticleSystem::Reload() {}
void IParticleSystem::DeActivate() {}
void IParticleSystem::Terminate() {}
void IParticleSystem::Stop() {}
void IParticleSystem::Start() {}
unsigned int IParticleSystem::IsEternal() const {
    return 0;
}
unsigned int IParticleSystem::IsActive() const {
    return 0;
}
unsigned int IParticleSystem::IsDying() const {
    return 0;
}
unsigned int IParticleSystem::IsMoving() const {
    return 0;
}
unsigned int IParticleSystem::IsRotating() const {
    return 0;
}
unsigned int IParticleSystem::IsDestroyable() const {
    return 0;
}
void IParticleSystem::SetDestroyable(bool) {}
CParticleDef *IParticleSystem::GetDef() const {
    return 0;
}
void IParticleSystem::Profile(bool) {}
CParticleSystem *IParticleSystem::AsProceduralParticleSystem() {
    return 0;
}
const CParticleSystem *IParticleSystem::AsProceduralParticleSystem() const {
    return 0;
}
MeshParticleSystem *IParticleSystem::AsMeshParticleSystem() {
    return 0;
}
const MeshParticleSystem *IParticleSystem::AsMeshParticleSystem() const {
    return 0;
}
void IParticleSystem::Destroy() {}
void IParticleSystem::Reset() {}

CPSManager::CPSManager() {}

int CPSManager::Init(CScreen *screen, CScene *scene) {
    if (s_bSingletonInitialized == 1) {
        return 0;
    }
    s_bSingletonInitialized = 1;
    CParticleSystem::InitClass(screen, scene);
    DisplaySizes();
    return 1;
}

int CPSManager::Reset() {
    CParticleSystem::ResetSystem();
    return 1;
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

void CPSManager::DeInitDefs() {
    MeshParticleSystem::DeInit();
    ParticleDefs::iterator it = g_particleDefs.begin(), end = g_particleDefs.end();
    for (; it != end; ++it) {
        delete it->second;
        it->second = 0;
    }
    g_particleDefs.clear();
}

void CPSManager::Update(float elapsed) { g_numCurrentTicks += elapsed; }
float CPSManager::GetCurrentTicks() { return g_numCurrentTicks; }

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

IParticleSystem *CPSManager::Create(const TriggerObject *trigger, unsigned int crc, bool addToScene,
                                    eParticleSystem type) {
    if (!crc) {
        crc = trigger->GetChildType();
    }
    IParticleSystem *system = Create(crc, false, type);
    if (system) {
        CMatrix transform;
        trigger->GetMatrix(transform);
        system->SetTMLocalToWorld(transform);
        if (addToScene) {
            g_scene.Add(*system, 0);
        }
    }
    return system;
}

static void DisplaySizes() {}
