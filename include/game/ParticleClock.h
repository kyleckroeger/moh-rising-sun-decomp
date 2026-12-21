#ifndef GAME_PARTICLE_CLOCK_H
#define GAME_PARTICLE_CLOCK_H

// Scoped static interface; no complete CPSManager storage declaration.
class IParticleSystem;
class CScreen;
class CScene;
class TriggerObject;
// Descriptive values from the CRC factory.
enum eParticleSystem {
    eParticleSystemDefault = 0,
    eParticleSystemProcedural,
    eParticleSystemMesh,
    eParticleSystemNone
};
class CPSManager {
  public:
    CPSManager();
    static int Init(CScreen *, CScene *);
    static IParticleSystem *Create(unsigned int, bool, eParticleSystem);
    static IParticleSystem *Create(const TriggerObject *, unsigned int, bool, eParticleSystem);
    static int InitDefs();
    static void DeInitDefs();
    static int Reset();
    static void Update(float);
    static float GetCurrentTicks();
};

#endif
