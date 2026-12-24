// AI-assisted reconstruction from GR8E69 Moh3.cpp. See docs/GameLoop.md.
#include "GameSettings.h"
#include "MohLoader.h"
#include "BootCardHandle.h"
#include <dolphin/dvd.h>
#include <string.h>

#include "LevelPlayer.h"
#include "OnePassScan.h"
#include "HeadsUpDisplay.h"
#include "GameLoop.h"
#include "LoopScreen.h"
#include "Shell.h"
#include "PauseMenu.h"

// Alloc writes the result into the caller's handle and returns its address.
extern "C" CardHandle *AllocateCard(CardHandle *) __asm__("Alloc__11CMemoryCard");
inline CardHandle::CardHandle(Init) { AllocateCard(this); }
inline OnePassScanTask::~OnePassScanTask() {}

class CFader {
  public:
    static CColor BLACK;
    static void FadeIn(CColor, float);
    static void FadeOut(CColor, float);
};
class CSaveGamePopup { public: static void DisableBackground(); static void EnableBackground(); };
class CSaveGameKeyboardPopup { public: static void Shutdown(); };
class CMemoryCardPopup { public: static void InitClass(); static void ShutdownClass(); };
namespace GBALink { void Init(); void Update(); }
namespace MotionBlur { void StopFrameBlur(); }
enum GcSwapDiscsMode { SwapInitial, SwapNext };
extern CStaticScreen g_StaticScreen;
extern CScreen *g_pScreen;
extern int g_bInMultiplayerMode;
extern int g_bMPEndLevel;
extern float g_mpTimeLimit;

// Keep the time scale separate so the aligned pool ends before the
// neighboring zero constant used by CShippingCheats::Reset.
static const struct { float scale; } MPTime __attribute__((section(".rodata.mpTimeScale"))) = {3596.4f};

extern "C" int MEM_totalunused(int);
extern "C" int MEM_largestunused(int);
void InitRomFont();
void InitCORE();
void RestoreCheats();
void GetLoadImageFileName(char *, int, int, int, int);
void GcDisplayLoadingScreen(const char *);
void LUAInit();
void InitAILuaInterface();
void LUAShutdown();
bool LevelExistsOnCurrentDisc(int, int);
int SwapDiscs(GcSwapDiscsMode);
void TLT_Init(int, int);
void Gameloop_LoadLevel(CStaticScreen *);
void Gameloop_Update(CStaticScreen *);
void Gameloop_Restart();
void Gameloop_Level_Epilogue();
void Gameloop_Shutdown();
unsigned char *CollisionTableEntry(EClsnId, EClsnId);
void MUSIC_Start(int, int, int);
int GetStringCRC(const char *);
void AmbientTrack_Select(int);
void PlayDemoMovie_Reset();
void ClearTimer();
void SoundSetVolumes(float, float);
void NightRunnerLoop();
void SlowMOH_Stop();
int DVDSafeRead(DVDFileInfo *, void *, int, int);
void RestartGame();

static inline void StartLoading() {
    SCoreGameSettings *settings = g_GameSettings.profile;
    g_StaticScreen.StartLoading(settings->saveData.mission, settings->saveData.level,
                                (ELanguages)settings->language, false);
}

static inline bool LevelOnDisc() {
    SCoreGameSettings *settings = g_GameSettings.profile;
    return LevelExistsOnCurrentDisc(settings->saveData.mission, settings->saveData.level);
}

static inline void StopFeedback(CInputManager &input, int i) {
    input.SetBlockVibrations(false, i);
    input.SetFeedback(i, 0, 0, 0.0f, 1.0f);
    input.SetFeedback(i, 0, 1, 0.0f, 1.0f);
}

static inline int GetNumDevices(const CInputManager &input) {
    return input.GetNumDevices();
}

static inline void SetImage(MohLoader &loader, const char *image) {
    strncpy(loader.loadingScreen, image, 79);
}

static inline void StartCard() {
    CardHandle card(CardHandle::Allocate);
    g_hMemoryCard = card;
}

// Single-pass scopes preserve ProDG scheduling across the startup calls
// and register lifetimes through the level restart paths.
int main() {
    MohLoaderGc *loader = (MohLoaderGc *)MohLoader::Instance();
    loader->ClearReturningFlag();
    InitRomFont();
    InitCORE();
    RestoreCheats();
    char image[80];
    GetLoadImageFileName(image, 0, -1, -1, -1);
    SetImage(*loader, image);
    if (loader->gameDataValid != true)
        GcDisplayLoadingScreen(image);
    StartCard();

    bool restarting = false;
    MEM_totalunused(0);
    do {
        MEM_largestunused(0);
    } while (false);
    LUAInit();
    InitAILuaInterface();
    CSaveGamePopup::DisableBackground();
    if (loader->gameDataValid == true) {
        StartLoading();
        SCoreGameSettings *settings = g_GameSettings.profile;
        float progress = 0.0f;
        if ((settings->saveData.mission == 1 || settings->saveData.mission == 5) &&
            settings->saveData.level != 16) {
            do {
                progress = 1.0f;
            } while (false);
        }
        if (progress == 1.0f)
            g_StaticScreen.DrawScreensFull();
        else {
            g_StaticScreen.DrawScreens();
            g_StaticScreen.DrawLoadingProgress(progress, "Before MemCard::OnStartup()");
            g_StaticScreen.DrawLoadingProgress(progress, "Before MemCard::OnStartup()");
        }
    }
    EPlayIntroMovie intro;
    unsigned int mission;
    CMemoryCardPopup::InitClass();
    do {
        intro = LegalMovie;
        mission = 1;
    } while (false);
    g_hMemoryCard.card->OnStartup();
    if (loader->gameDataValid != true)
        GcDisplayLoadingScreen(image);
    g_StaticScreen.intro = LevelIntro;
    if (loader->gameDataValid != true) {
        OnePassScanTask scan;
        g_pScreen->SetClear(false);
        if (!loader->unknown58) {
            g_GameSettings.SetCurrentMissionAndLevel(mission, 16);
            g_StaticScreen.intro = intro;
        } else {
            StartLoading();
            g_StaticScreen.DrawScreens();
            g_StaticScreen.DrawLoadingProgress(0.0f, "After MemCard::OnStartup()");
            g_StaticScreen.DrawLoadingProgress(0.0f, "After MemCard::OnStartup()");
        }
    }
    g_GameFlow.levelIsShell = g_GameSettings.CurrentLevelIsShell();
    g_GameSettings.PerformLevelReset();
    g_GameFlow.startingMP = false;
    g_GameFlow.levelEnding = 0;
    if (!LevelOnDisc())
        SwapDiscs(SwapInitial);
    TLT_Init(g_GameSettings.profile->saveData.mission, g_GameSettings.profile->saveData.level);
    if (loader->gameDataValid != true)
        GcDisplayLoadingScreen(image);
    Gameloop_LoadLevel(&g_StaticScreen);
    g_StaticScreen.StopLoading();
    if (g_bInMultiplayerMode)
        *CollisionTableEntry((EClsnId)8, (EClsnId)3) = 1;
    if (g_GameSettings.GetCurrentSavePointID())
        g_GameSettings.RestoreSerializedData();
    GBALink::Init();
    CSaveGamePopup::EnableBackground();

restart:
    do {
        CFader::FadeIn(CFader::BLACK, 30.0f);
    } while (false);
    if (g_GameSettings.GetCurrentSavePointID())
        g_GameSettings.RestoreLevelAudio();
    if (!restarting && g_GameSettings.GetCurrentSavePointID())
        g_GameSettings.RestoreCoreLevelStats();
    if (g_bInMultiplayerMode) {
        int limit = g_GameSettings.profile->players[0].unknown_0;
        if (limit)
            g_mpTimeLimit = limit * MPTime.scale;
        g_GameSettings.profile->ResetDMStats();
        MUSIC_Start(0, 500, 0);
        AmbientTrack_Select(GetStringCRC("DM_Amb"));
    }
    if (!restarting)
        g_GameSettings.StoreSaveData(false);
    g_scene.GetPlayer(0)->Hud().Reset();
    restarting = false;
    g_inputMgr.Reset();
    for (int i = 0; i < (unsigned char)GetNumDevices(g_inputMgr); ++i) {
        StopFeedback(g_inputMgr, i);
        g_inputMgr.Update(1.0f);
    }
    do {
        PlayDemoMovie_Reset();
        g_GameFlow.unknown_0 = 1;
        ClearTimer();
        int player = g_GameSettings.profile->profileIndex[0];
        SoundSetVolumes(g_GameSettings.profile->profiles[player].volumeA,
                        g_GameSettings.profile->profiles[player].volumeB);
        while (!g_GameFlow.levelEnding && !g_GameFlow.startingMP && !g_GameFlow.unknown_10) {
            Gameloop_Update(&g_StaticScreen);
            GBALink::Update();
            NightRunnerLoop();
        }
    } while (false);
    g_GameFlow.unknown_0 = 0;
    for (int i = 0; i < (unsigned char)GetNumDevices(g_inputMgr); ++i)
        StopFeedback(g_inputMgr, i);
    g_inputMgr.Update(1.0f);
    g_GameSettings.CalculateLevelStats();
    SlowMOH_Stop();
    MotionBlur::StopFrameBlur();
    if (!g_GameSettings.profile->saveData.levelWon && !g_GameFlow.startingMP) {
        restarting = true;
        CFader::FadeOut(CFader::BLACK, 0.0f);
        g_screen.SetClear(true);
        g_StaticScreen.DrawLoadingText();
        Gameloop_Restart();
        g_GameFlow.levelEnding = 0;
        g_GameFlow.unknown_10 = 0;
        goto restart;
    }
    do {
        CSaveGamePopup::EnableBackground();
        if (g_scene.GetPlayer(0) && !g_GameFlow.unknown_10 && !g_bInMultiplayerMode)
            g_scene.GetPlayer(0)->SetFinishedLevelData();
    } while (false);
    Gameloop_Level_Epilogue();
    do {
        if (g_bInMultiplayerMode && g_PauseScreen.restartPending) {
            do {
                g_PauseScreen.restartPending = 0;
                CFader::FadeOut(CFader::BLACK, 0.0f);
                g_screen.SetClear(true);
                g_StaticScreen.DrawLoadingText();
                Gameloop_Restart();
                g_bMPEndLevel = 0;
                g_GameFlow.levelEnding = 0;
                g_GameFlow.unknown_10 = 0;
            } while (false);
            goto restart;
        }
    } while (false);

    g_GameSettings.SetPrevMissionAndLevel(g_GameSettings.profile->saveData.mission,
                                          g_GameSettings.profile->saveData.level);
    g_GameSettings.SetCurrentMissionAndLevel(g_GameSettings.nextMission, g_GameSettings.nextLevel);
    g_GameSettings.SaveData();
    if (!LevelOnDisc() && SwapDiscs(SwapNext))
        g_GameSettings.SetCurrentMissionAndLevel(1, 16);
    do {
        DVDFileInfo file;
        DVDFastOpen(DVDConvertPathToEntrynum("opening.bnr"), &file);
        // Read the first 128 bytes into an aligned range in the stack buffer.
        char buffer[160];
        DVDSafeRead(&file, (void *)(((unsigned int)buffer + 31) & ~31), 128, 0);
        DVDClose(&file);
    } while (false);
    Gameloop_Shutdown();
    loader->gameDataValid = true;
    g_GameFlow.startingMP = false;
    CSaveGameKeyboardPopup::Shutdown();
    CMemoryCardPopup::ShutdownClass();
    LUAShutdown();
    MEM_totalunused(0);
    MEM_largestunused(0);
    RestartGame();
    for (;;) {}
}
