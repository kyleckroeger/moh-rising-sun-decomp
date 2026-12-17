// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#include "GameLoop.h"
#include "LevelAllocationScope.h"
#include "LevelFactories.h"
#include "GameSettings.h"
#include "WorldObject.h"
#include "PauseMenu.h"
#include "ShellManager.h"
#include "ParticleClock.h"
#include "Projector.h"
#include "DecalManager.h"
#include "LoopScreen.h"
#include "SkyBox.h"
#include "SoundManager.h"

extern int g_LoopState;
extern int g_NumPlayers;
extern int g_bInMultiplayerMode;
extern int g_idSet[4];
extern CDrawContext *g_pDrawContext;
extern CPlayerObject *g_pPlayers[4];
void WaitScreen();
void BotRestart();
void BSUtilShutdownScriptingSystem();
void UnloadLevelSoundModules();
void ShutdownSubtitles();
void TLT_Shutdown();

class CHeadsUpDisplay {
  public:
    static void Shutdown();
};
class CCompartment {
  public:
    static void UnLoadShared();
};
class CLight {
  public:
    static void ResetClass();
};
class CDestructorQueue {
  public:
    static void Reset();
};
namespace EALA {
    namespace Character {
        class Animation {
          public:
            static void Shutdown();
        };
        class SkeletonData {
          public:
            static void Shutdown();
        };
    }
    class EAGLLoader {
      public:
        static void Shutdown();
    };
}

void Gameloop_Shutdown() {
    Gameloop_Progress(0.0001f, "Shutdown");
    LevelAllocationScope scope("Gameloop_Shutdown");
    g_LoopState = 5;
    WaitScreen();
    g_LoopState = 5;
    CHeadsUpDisplay::Shutdown();
    g_scene.Shutdown();
    CSkyBox::DestroyInstance();
    delete (ISceneNode *)g_pWorld;
    g_pWorld = 0;
    CCompartment::UnLoadShared();
    for (int i = 0; i < g_NumPlayers; ++i) {
        if (g_pPlayers[i]) {
            // The constructor installs the BSGO_Player vtable at +0x10e0.
            ((IDestructible *)((char *)g_pPlayers[i] + 0x10e0))->Destroy();
            delete (ISceneNode *)g_pPlayers[i];
            g_pPlayers[i] = 0;
        }
    }
    if (g_bInMultiplayerMode)
        BotRestart();
    g_BulletFactory.Shutdown();
    g_WeaponFactory.Shutdown();
    g_pWeaponFactory = 0;
    g_pBulletFactory = 0;
    CStaticObjectFactory::Shutdown();
    g_AnimObjFactory.Shutdown();
    CDecalManager::ResetSingleton();
    CGlare::ShutdownClass();
    CProjector::ShutdownClass();
    CPSManager::Reset();
    CPSManager::DeInitDefs();
    CLight::ResetClass();
    CStaticMesh::UnRegisterAllTextures();
    EALA::Character::Animation::Shutdown();
    EALA::Character::SkeletonData::Shutdown();
    EALA::EAGLLoader::Shutdown();
    BSUtilShutdownScriptingSystem();
    AI::Shutdown();
    g_Shell.Shutdown();
    g_PauseScreen.Shutdown();
    cSoundMan &sound = g_SoundMan;
    sound.RemoveSoundBanks();
    sound.schedule.Shutdown();
    UnloadLevelSoundModules();
    if (!g_GameSettings.GetCurrentSavePointID()) {
        for (int i = 0; i < 4; ++i) {
            g_GameSettings.SetCurrentCompartmentID(i, 0);
            g_idSet[i] = i;
        }
    }
    ShutdownSubtitles();
    TLT_Shutdown();
    CDestructorQueue::Reset();
    if (g_pDrawContext) {
        g_screen.DeleteDrawContext(g_pDrawContext);
        g_pDrawContext = 0;
    }
    WaitScreen();
}
