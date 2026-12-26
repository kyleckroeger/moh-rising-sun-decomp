// AI-assisted reconstruction from GR8E69 of what is left of source/gfx/eaglparticlesystem.cpp: its two pools, which nothing
// uses, and their construction at startup.
#include "profile.h"
#include "FreePool.h"

// Only the name of the class and of AllocModel are known. AllocModel is a stand-in for the function that the startup
// function is named after, the file's first; the original linker dropped it with the rest.
class EaglParticleSystem {
  public:
    void AllocModel();
};
void EaglParticleSystem::AllocModel() {}

// What the second list holds is inferred from its name only.
FreePool<EaglParticleSystem> g_eaglParticleSystemOurList;
FreePool<EaglParticleSystem> g_eaglParticleSystemEaglList;
