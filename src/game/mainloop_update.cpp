// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#include "GameLoop.h"
#include "LoopViewport.h"
#include "LevelAllocationScope.h"
#include "Screen.h"
#include "CameraShake.h"
#include "GameSettings.h"
#include "Shell.h"
#include "PauseMenu.h"
#include "ShellManager.h"
#include "ParticleClock.h"
#include "FrameSound.h"
#include "NPCVocal.h"

namespace MotionBlur { void Update(float); void Pause(); }
namespace EALA { namespace Character { class Animation { public: static void Update(); }; } }
class CDestructorQueue { public: static void Execute(); };
class CBotMan { public: void Update(float); };
extern CBotMan g_BotMan;
extern CPlayerObject *g_pPlayers[4];
extern int g_NumPlayers;
extern int g_bInMultiplayerMode;
extern int g_LoopState;
extern float g_frameDel;
extern float g_numTicks;
extern int g_logicalFrameNum;
extern int g_StopSimulation;
extern float g_mpTimeLimit;
extern int g_bMPEndLevel;

extern "C" int ScreenshotIsActive();
extern "C" void SYNCTASK_run(int);
void PlayDemoMovie_Update(float, CStaticScreen *);
void BSUtilUpdate(float);
void SlowMOH_Update(float &);
void UpdateCameras(float);
void UpdateSubtitles(float);
void Gameloop_Draw(float);
void SoundSync();
void WaitScreen();

void Gameloop_Update(CStaticScreen *screen) {
    LevelAllocationScope scope("Gameloop_Update");
    g_LoopState = 2;
    float elapsed = g_frameDel;
    if (ScreenshotIsActive())
        elapsed = 0.0f;
    ++g_logicalFrameNum;
    g_numTicks = elapsed;
    float dt = elapsed;
    // SlowMOH_Update changes dt in place. Subtitles keep the original frame delta.
    float realTime = dt;
    g_viewport.SetRect(0.0f, 0.0f, CScreen::m_sWidth, CScreen::m_sHeight);
    g_inputMgr.Update(dt);
    PlayDemoMovie_Update(dt, screen);
    g_StopSimulation = ScreenshotIsActive() != 0;
    if (!g_PauseScreen.paused && !g_PauseScreen.inMenu && !g_StopSimulation) {
        BSUtilUpdate(dt);
        if (g_bInMultiplayerMode && !(g_mpTimeLimit <= 0.0f)) {
            g_mpTimeLimit -= dt;
            if (!(g_mpTimeLimit > 0.0f)) {
                g_mpTimeLimit = -1.0f;
                g_bMPEndLevel = 1;
            } else {
                float time = g_mpTimeLimit * 0.000278055872f;
                for (int i = 0; i < g_NumPlayers; ++i)
                    g_scene.GetPlayer(i)->remainingTime = time;
            }
        }
        SlowMOH_Update(dt);
        MotionBlur::Update(dt);
        CDestructorQueue::Execute();
        UpdateCameras(dt);
        g_GameSettings.UpdateLevelTimer(g_scene.GetPlayer(0), (int)dt);
        if (g_bInMultiplayerMode)
            g_BotMan.Update(dt);
        g_aigAIFilterGlobalObject.UpdateFromGlobals(dt);
        g_scene.Update(dt);
        CPSManager::Update(dt);
        g_aigAIFilterGlobalObject.UpdateToGlobals();
    } else {
        MotionBlur::Pause();
    }
    UpdateSubtitles(realTime);
    ServiceSound(g_SoundMan, dt);
    g_npcVocalMan.Update(dt);
    if (g_GameFlow.levelIsShell)
        g_Shell.Process((int)(dt * 20.0f));
    else if (g_logicalFrameNum > 3)
        g_PauseScreen.Update(dt);
    Gameloop_Draw(dt);
    SYNCTASK_run(0);
    EALA::Character::Animation::Update();
    SoundSync();
    g_Shell.PerformPostDrawUpdates();
    int i;
    for (i = 0; i < g_NumPlayers; ++i)
        if (g_pPlayers[i] && !(g_pPlayers[i]->GetHitpoints() > 0.0f))
            break;
    if (i == g_NumPlayers) {
        g_GameSettings.PerformSavePointResponse();
        g_GameSettings.Validate();
    }
    if (!g_GameFlow.levelEnding && !g_GameFlow.startingMP && !g_GameFlow.unknown_10)
        WaitScreen();
    g_PauseScreen.unknown_14 = 1;
}
