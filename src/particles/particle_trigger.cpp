// AI-assisted GR8E69 reconstruction. See docs/research/particle-manager.md.
#include "ParticleClock.h"
#include "ParticleRecipe.h"
#include "TriggerObject.h"

IParticleSystem *CPSManager::Create(const TriggerObject *trigger, unsigned int crc, bool addToScene,
                                    eParticleSystem type) {
    if (!crc) {
        crc = trigger->GetChildType();
    }
    IParticleSystem *system = Create(crc, false, type);
    if (system) {
        CMatrix transform;
        CMatrix *localToWorld = &transform;
        if (!CMatrix::s_ClassInit) {
            CMatrix::InitClass();
        }
        trigger->GetMatrix(*localToWorld);
        system->SetTMLocalToWorld(*localToWorld);
        if (addToScene) {
            g_scene.Add(*system, 0);
        }
    }
    return system;
}

static void DisplaySizes() {}
