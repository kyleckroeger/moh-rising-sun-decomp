// PauseMenu.cpp: pausing, restarting and leaving a level, the unplugged-controller prompt and the cheat codes.
// AI-assisted GR8E69 reconstruction. See docs/Frontend.md, docs/research/frontend-shell-state.md and
// docs/research/frontend-mp-options.md.
#include "FEString.h"
#include "FESimpleImage.h"
#include "profile.h"
#include <map>
#include "FEImage.h"
#include "DwiContainers.h"
#include "Sphere.h"
#include "GameObjects.h"
#include "MoviePlayerAlloc.h"
#include "CRC.h"
#include "PauseMenu.h"
#include "GameSettingsViews.h"
#include "PackageHandlers.h"
#include "ShellManager.h"
#include "Shell.h"
#include "StaticScreen.h"
#include "PlayerObject.h"
#include "Camera.h"
#include "Viewport.h"
#include "LoopScreen.h"
#include "DrawContext.h"
#include "FrameSound.h"
#include "SoundControls.h"
#include <string.h>

void DebugMsg(const char *, ...);
void WaitScreen();
extern "C" void SYNCTASK_run(int);
extern float g_frameDel;
extern IMovingSceneNode *g_pTriggeringPlayer;

static int g_iWaitCount = 0;

// Controller sequences, four bytes each without a terminator.
static const char IMMORTALITY_CHEAT[4] = {3, 12, 64, 16};
static const char REPLAYITEM_CHEAT[4] = {16, 16, 12, 12};
static const char BULLETSHIELD_CHEAT[4] = {3, 12, 3, 12};
static const char UNLIMITEDAMMO_CHEAT[4] = {3, 16, 12, 64};

static inline void PrepareView(CCamera &camera, CScreen &screen) {
    camera.frustum.Set(camera, screen, g_viewport);
    camera.frustum.Transform(camera.localToWorld);
}

static inline void ProcessMenu(ShellManager &shell, unsigned int ticks) {
    shell.Process(ticks);
}

CPauseMenu::CPauseMenu() {
    unknown_4 = 0;
    unknown_8 = 0;
    initialized = 0;
    paused = 0;
    unknown_14 = 0;
    inMenu = 0;
    wasInMenu = 0;
    unknown_68 = 0;
    unknown_6c = 0;
    unplugged = 0;
    screenName = 0;
    enabled = 0;
    unknown_84 = 0;
}

CPauseMenu::~CPauseMenu() { Shutdown(); }
void CPauseMenu::Shutdown() {
    if (unplugged) delete unplugged;
    unplugged = 0;
    initialized = 0;
}

void CPauseMenu::Init() {
    if (!initialized) {
        initialized = 1;
        g_Shell.Startup(0);
        unplugged = new ("source/UserInterface/PauseMenu.cpp:214") CUnplugged;
        unplugged->Init();
        controllingPlayer = 0;
        controllerPort = 0;
        g_iWaitCount = 0;
        unknown_14 = 0;
        enabled = g_StaticScreen.intro == LegalIntro ? 0 : 1;
        unknown_84 = 0;
        if (enabled && g_GameSettings.profile->unknown_321e4 == -1) enabled = 0;
    }
    screenName = g_bInMultiplayerMode ? "MPPause.fng" : "Pause.fng";
}

void CPauseMenu::Reset(const char *screen, bool all) {
    if (all) {
        for (int i = 0; i < g_NumPlayers; i++) g_Shell.engine->activeMask |= 1 << (unsigned char)i;
    } else {
        for (int i = 0; i < g_NumPlayers; i++) g_Shell.engine->activeMask &= ~(1 << (unsigned char)i);
        g_Shell.engine->activeMask |= 1 << controllingPlayer;
    }
    g_Shell.Reset(screen);
}

void CPauseMenu::QuitToShell(bool keep) {
    paused = 0;
    g_GameFlow.startingMP = 1;
    g_GameSettings.profile->saveData.quitFlag = keep;
    g_GameSettings.SetPrevMissionAndLevel(g_GameSettings.profile->saveData.mission, g_GameSettings.profile->saveData.level);
    g_GameSettings.SetNextMissionAndLevel(1, 16, 0);
}

void CPauseMenu::RestartLevel() {
    paused = 0;
    g_GameSettings.RestoreLevelStartData();
    g_GameFlow.levelEnding = 1;
}

void CPauseMenu::MPRestartLevel() {
    int one = 1;
    paused = 0;
    restartPending = one;
    g_GameSettings.RestoreLevelStartData();
    g_GameFlow.levelEnding = one;
}

void CPauseMenu::UnpauseGame() {
    paused = 0;
    SOUND_PauseAll(false);
}

void CPauseMenu::DoGameloop(const char *name) {
    int savedPause = paused;
    int reset = 0;
    paused = 1;
    while (unknown_4) {
        g_inputMgr.Update(g_frameDel);
        ServiceSound(g_SoundMan, g_frameDel);
        if (g_Shell.HasScreen(screenName)) {
            ProcessMenu(g_Shell, 20);
            ProcessMenu(g_Shell, 20);
            ProcessMenu(g_Shell, 20);
            ProcessMenu(g_Shell, 20);
            ProcessMenu(g_Shell, 20);
            Reset(name, true);
        } else if (!reset) {
            reset = 1;
            Reset(name, true);
        }
        ProcessMenu(g_Shell, (int)(g_frameDel * 20.0f));
        g_viewport.SetRect(0.0f, 0.0f, CScreen::m_sWidth, CScreen::m_sHeight);
        PrepareView(g_camera, g_screen);
        UpdateUnplugged();
        g_screen.GetOrthographicDrawContext()->BeginDraw(false);
        g_Shell.Draw();
        DrawUnplugged();
        g_screen.GetOrthographicDrawContext()->EndDraw();
        g_Shell.PerformPostDrawUpdates();
        SYNCTASK_run(0);
        SoundSync();
        WaitScreen();
    }
    paused = savedPause;
}

void CPauseMenu::ProcessUIEvent(unsigned int, unsigned int, FEObject *, FEPackage *) {}
void CPauseMenu::ProcessSoundEvent(unsigned int message, unsigned int, FEObject *, FEPackage *) {
    if (message == 0x0c407210 || message == 0xabc08912) PlayScriptedSoundFromCode("PauseButton");
}

int CPauseMenu::UpdateUnplugged() {
    if (!initialized) return 0;
    static int iUnpluggedPlayerID;
    int pause = paused;
    if (g_bInMultiplayerMode || g_bCoopMultiplayer) {
        for (int player = 0; player < g_NumPlayers; ++player) {
            CInputManager &input = g_inputMgr;
            unsigned char port = input.GetPortNum(player);
            if (input.GetCurrentState(port) == 2) {
                if (iUnpluggedPlayerID == player) unknown_6c = 0;
                if (input.GetValue(player, 112) && !inMenu && unknown_14) {
                    if (paused) {
                        if (player == (signed char)controllingPlayer) {
                            PlayScriptedSoundFromCode("PauseButton");
                            pause = 0;
                            break;
                        }
                    } else {
                        controllingPlayer = player;
                        controllerPort = port;
                        pause = 1;
                        break;
                    }
                }
            }
        }
    } else {
        CInputManager &input = g_inputMgr;
        unknown_6c = 0;
        controllerPort = -1;
        if (input.GetCurrentState(input.GetPortNum(0)) == 2 || !enabled) {
            unknown_6c = 0;
            if (!enabled && input.CheckControllers(false)) {
                enabled = 1;
                unknown_84 = 1;
            }
            if (unknown_84) {
                signed char port = g_inputMgr.field2400;
                if (port != -1) {
                    g_inputMgr.SetSPLockedPort(port);
                    g_GameSettings.profile->unknown_321e4 = port;
                    unknown_84 = 0;
                }
            }
            if (g_inputMgr.GetValue(0, 112) && !inMenu && unknown_14) {
                PlayScriptedSoundFromCode("PauseButton");
                pause = paused ^ 1;
            }
        }
    }
    return pause;
}

void CPauseMenu::Update(float elapsed) {
    int pause = UpdateUnplugged();
    if (!unknown_14) pause = 0;
    if (paused) {
        if (pause) pause = CheckCheatCodes() ^ 1;
        if (paused && !pause) {
            Reset(0, false);
            SOUND_PauseAll(false);
        }
    }
    int started = 0;
    if (pause && !paused) {
        Reset(screenName, false);
        SOUND_PauseAll(true);
        unknown_68 = started;
        history[0] = started;
        started = 1;
    }
    paused = pause;
    if ((pause || inMenu) && !started) g_Shell.Process((int)(elapsed * 20.0f));
    if (wasInMenu && !inMenu && !paused) Reset(0, false);
    wasInMenu = inMenu;
}

void CPauseMenu::DrawUnplugged() {
    if (initialized && (paused || inMenu) && unknown_6c) {
        int state = g_inputMgr.GetCurrentState(controllerPort);
        int prompt = 1;
        switch (state) {
        case 0:
            prompt = 2;
            break;
        case 1:
            prompt = 4;
            break;
        }
        unplugged->Display((signed char)controllerPort, (CUnplugged::ePrompt)prompt);
    }
}

void CPauseMenu::Draw() {
    if (paused || inMenu) {
        if (!inMenu) {
            FEPackage *screen = (FEPackage *)g_Shell.GetPauseScreen();
            if (screen) {
                FEObject *text = screen->FindObjectByName("Press START Text");
                FEObject *source = screen->FindObjectByName("Press START Text Minus Button Word");
                if (text && source) {
                    ((FEString *)text)->text = (const short *)((FEString *)source)->text.text;
                    text->flags |= 0x00400000;
                }
            }
        }
        g_Shell.Draw();
        DrawUnplugged();
    }
}

int CPauseMenu::CheckCheatCodes() {
    int recognized = 0;
    signed char code = (g_inputMgr.GetValue(0, 122) & 1)
                     | ((g_inputMgr.GetValue(0, 122) & 1) << 1)
                     | ((g_inputMgr.GetValue(0, 123) & 1) << 2)
                     | ((g_inputMgr.GetValue(0, 123) & 1) << 3)
                     | ((g_inputMgr.GetValue(0, 118) & 1) << 4)
                     | ((g_inputMgr.GetValue(0, 121) & 1) << 5)
                     | ((g_inputMgr.GetValue(0, 120) & 1) << 6)
                     | ((g_inputMgr.GetValue(0, 113) & 1) << 7);
    if (code && unknown_68 < 63) {
        history[unknown_68++] = code;
        history[unknown_68] = 0;
    }
    if (!strncmp(history, IMMORTALITY_CHEAT, 4)) {
        g_cheats.invincible = !g_cheats.invincible;
        DebugMsg("PlayerIsInvincible %s\n", g_cheats.invincible ? "ON" : "OFF");
        recognized = 1;
        if (g_cheats.invincible) {
            for (int i = 0; i < g_NumPlayers; ++i) g_pPlayers[i]->SetHealthMax();
        }
    } else if (!strncmp(history, REPLAYITEM_CHEAT, 4)) {
        if (CurrentRecordHasReplayItem(0)) g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].replayItems &= ~1;
        else g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].replayItems |= 1;
        DebugMsg("PlayerHasAllReplayItems %s\n", CurrentRecordHasReplayItem(0) ? "ON" : "OFF");
        recognized = 1;
    } else if (!strncmp(history, BULLETSHIELD_CHEAT, 4)) {
        g_cheats.unknown_14 = !g_cheats.unknown_14;
        DebugMsg("BulletShield %s\n", g_cheats.unknown_14 ? "ON" : "OFF");
        recognized = 1;
    } else if (!strncmp(history, UNLIMITEDAMMO_CHEAT, 4)) {
        g_cheats.infiniteAmmo = !g_cheats.infiniteAmmo;
        DebugMsg("BulletShield %s\n", g_cheats.infiniteAmmo ? "ON" : "OFF");
        recognized = 1;
    }
    return recognized;
}

// A stand-in: the two functions below no longer play their movies, but the extension is still in the string pool.
static void SetMovieExtension(char *extension) { strcpy(extension, ".MAD"); }

void CPauseMenu::PlayHistoricalMovie() {
    unsigned char frameStorage[336 - 8];
    WaitScreen();
    WaitScreen();
    WaitScreen();
}

void CPauseMenu::PlayLettersMovie() {
    unsigned char frameStorage[336 - 8];
    WaitScreen();
    WaitScreen();
    WaitScreen();
}

void CPauseMenu::PushSaveScreen() {
    controllingPlayer = g_pTriggeringPlayer->GetPlayerIndex();
    if (g_bCoopMultiplayer || g_Shell.inCoop) g_Shell.coopPausePlayer = (signed char)controllingPlayer;
    Reset(0, false);
    HandlerSaveSlotSelect::Push();
    BeginSaving();
}

void CPauseMenu::BeginSaving() { inMenu = 1; }
