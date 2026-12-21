// AI-assisted GR8E69 reconstruction. See docs/research/particle-manager.md.
#include "ParticleClock.h"
#include "ParticleRecipe.h"
extern int s_bSingletonInitialized;
void DisplaySizes();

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
