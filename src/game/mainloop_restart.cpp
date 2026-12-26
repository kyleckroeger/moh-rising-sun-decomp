// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#include "GameLoop.h"
#include "LevelAllocationScope.h"
#include "LevelFactories.h"
#include "GameSettings.h"
#include "WorldObject.h"
#include "PauseMenu.h"
#include "ShellManager.h"
#include "ParticleClock.h"
#include "DecalManager.h"
#include "Objectives.h"
#include "GameSettingsViews.h"
#include "Screen.h"
#include "Camera.h"
#include "SkyBox.h"
#include "Light.h"
#include "Shell.h"
#include "LevelPlayer.h"

void BSUtilInitScriptingSystem(bool);

class CDestructorQueue { public: static void Reset(); };
class CCompartment { public: static void GlobalReset(); };

static inline void ClearLinks(void *node) {
    NodeLinks *links = (NodeLinks *)node;
    links->field18 = links->field1c = 0;
}

extern int g_LoopState;
extern int g_logicalFrameNum;
extern int g_bCoopFullscreen;
extern int g_bBeginMPEndGameFadeOut;
extern float g_MPShowScoreTimer;
extern int g_OneShotLoadState;
void BotRestart();
void RestartPlayer(CPlayerObject *, bool, unsigned char);
void FindPlayerStartTriggerAndCreatePlayer(int, unsigned int);
void LoadLevelSettings();
void SoundQuickRestart();
void RestartSubtitles();
void SoundSync();
void WaitScreen();
void SoundSetMasterVolume(int);
void LoadOneShotSound(int, int, int);
extern "C" void SYNCTASK_run(int);

void Gameloop_Restart() {
    LevelAllocationScope scope("Gameloop_Restart");
    g_LoopState = 4;
    CLight::ResetClass();
    g_scene.Reset();
    ClearLinks(&g_camera);
    ClearLinks(&g_pPlayers[0]->camera);
    g_scene.SetCamera(&g_camera);
    CGlare::ResetClass();
    CSkyBox *sky = CSkyBox::GetInstance();
    ClearLinks(sky);
    g_scene.Add(*sky, 0);
    g_GameSettings.RestoreSaveData();
    CCompartment::GlobalReset();
    g_pWorld->ReleaseAll();
    Gameloop_AcquireCompartments(true);
    g_AnimObjFactory.Reset();
    CStaticObjectFactory::Reset();
    CPSManager::Reset();
    g_BulletFactory.Reset();
    g_WeaponFactory.Reset();
    CDecalManager::Reset();
    CDestructorQueue::Reset();
    g_bCoopFullscreen = 0;
    if (g_bInMultiplayerMode)
        BotRestart();
    g_Objectives.Reset();
    g_LoopState = 1;
    g_BSGOPlayer.sceneNode = 0;
    AI::Restart();
    BSUtilInitScriptingSystem(true);
    if (g_bInMultiplayerMode) {
        for (int i = 0; i < g_NumPlayers; ++i) {
            int offset = 8 + i * sizeof(SMPPlayerSlot);
            SMPPlayerData *data = (SMPPlayerData *)((char *)MPSetup() + offset);
            g_pPlayers[i]->ReInit();
            g_pPlayers[i]->playerIndex = i;
            ResetNodeLinks(g_pPlayers[i]);
            g_pPlayers[i]->viewWord = *((unsigned char *)(data + 1));
            BSGO_Player &script = g_pPlayers[i]->scriptObject;
            script.sceneNode = 0;
            g_inputMgr.SetBlockVibrations(false, i);
            RestartPlayer(g_pPlayers[i], true, data->restartIndex);
            g_pPlayers[i]->InitMultiplayer(data, false);
            g_scene.AddPlayer(g_pPlayers[i]);
        }
        if (g_NumPlayers == 1)
            g_pPlayers[0]->viewWord = 0;
        else if (g_NumPlayers == 2) {
            g_pPlayers[0]->viewWord = 0;
            g_pPlayers[1]->viewWord = 1;
        }
        g_bBeginMPEndGameFadeOut = 1;
        g_MPShowScoreTimer = 1.0f;
    } else {
        g_pPlayers[0]->ReInit();
        ResetNodeLinks(g_pPlayers[0]);
        g_pPlayers[0]->scriptObject.sceneNode = 0;
        g_scene.AddPlayer(g_pPlayers[0]);
        FindPlayerStartTriggerAndCreatePlayer(0, g_GameSettings.GetCurrentSavePointID());
    }
    LoadLevelSettings();
    ClearLinks(g_pWorld);
    g_scene.SetWorld(g_pWorld);
    SoundQuickRestart();
    RestartSubtitles();
    int mission = g_GameSettings.profile->saveData.mission;
    if (mission == 1 || mission == 5) {
        while (g_OneShotLoadState == 1) {
            SYNCTASK_run(0);
            SoundSync();
            WaitScreen();
        }
        if (g_GameSettings.GetCurrentSavePointID()) {
            if (g_GameSettings.GetCurrentOneShotBankID() >= 0)
                LoadOneShotSound(g_GameSettings.GetCurrentOneShotBankID(), g_GameSettings.profile->saveData.mission,
                                 g_GameSettings.profile->saveData.level);
        } else {
            LoadOneShotSound(1, g_GameSettings.profile->saveData.mission, g_GameSettings.profile->saveData.level);
        }
    } else {
        g_OneShotLoadState = 2;
    }
    while (g_pWorld->streaming > 0 || g_OneShotLoadState == 1) {
        SYNCTASK_run(0);
        SoundSync();
        ((ISceneNode *)g_pWorld)->BeginUpdate(1.0f);
        WaitScreen();
    }
    SoundSetMasterVolume(127);
    g_GameSettings.RestoreSerializedData();
    if (!g_GameFlow.levelIsShell)
        g_PauseScreen.Reset(0, false);
    g_logicalFrameNum = 0;
}
