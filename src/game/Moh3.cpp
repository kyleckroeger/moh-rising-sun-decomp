// AI-assisted reconstruction from GR8E69 Moh3.cpp: the program's entry point, the loader that carries the game data from one
// module to the next, and the messages shown for disc errors. See docs/GameLoop.md.

// The file's objects lie in the order of their first declarations, which the original's headers gave.
class ShellManager;
class CPauseMenu;
class CGameSettings;
struct CardHandle;
class CStaticScreen;
class CShippingCheats;
class CScreenEAGL;
struct GameFlowView;
extern ShellManager g_Shell;
extern CPauseMenu g_PauseScreen;
extern CGameSettings g_GameSettings;
extern CardHandle g_hMemoryCard;
extern CStaticScreen g_StaticScreen;
extern CShippingCheats g_cheats;
extern CScreenEAGL g_screen;
extern GameFlowView g_GameFlow;

#include "profile.h"
#include <map>
#include "DwiContainers.h"
#include "Sphere.h"
#include "GameObjects.h"
#include "CRC.h"
#include "FEngStandard.h"
#include "FEString.h"
#include "FESimpleImage.h"
#include "FEImage.h"
#include "RcmpMadCodec.h"
#include <string.h>
#include <dolphin/dvd.h>
#include <dolphin/mtx.h>
#include "BootCardHandle.h"
#include "BootClock.h"
#include "Bullet.h"
#include "Camera.h"
#include "CameraShake.h"
#include "Color.h"
#include "Compartment.h"
#include "DestructorQueue.h"
#include "DrawContextEAGL.h"
#include "EAGLMaterial.h"
#include "Fader.h"
#include "Font.h"
#include "GCPADStatus.h"
#include "Game.h"
#include "GameSettings.h"
#include "GameSettingsViews.h"
#include "LevelAllocationScope.h"
#include "Light.h"
#include "LoopScreen.h"
#include "MemoryCardPopup.h"
#include "MohLoader.h"
#include "MohModule.h"
#include "MotionBlur.h"
#include "MoviePlayer.h"
#include "CardScanTask.h"
#include "ParticleClock.h"
#include "PauseMenu.h"
#include "SaveGameKeyboardPopup.h"
#include "SceneNode.h"
#include "SceneObjects.h"
#include "Screen.h"
#include "Shell.h"
#include "ShellManager.h"
#include "SkyBox.h"
#include "Sprite.h"
#include "StringCRC.h"
#include "StaticMesh.h"
#include "StaticScreen.h"

extern "C" {
int DVDSetAutoFatalMessaging(int);
unsigned int VIGetTvFormat();
int OSGetResetButtonState();
void VIWaitForRetrace();
void VISetBlack(int);
void VIFlush();
void OSResetSystem(int, unsigned int, int);
long long OSGetTime();
unsigned int OSGetTick();
void GXAbortFrame();
void PPCSync();
unsigned int CPU_detect();
int TIMER_init(int);
void TIMER_restore();
void THREAD_init();
void THREAD_restore();
void THREAD_yieldticks(int);
void SYNCTASK_init();
void SYNCTASK_add(void (*)(int, int), int, int);
void SYNCTASK_del(void (*)());
void SYNCTASK_run(int);
void PAD_init();
void PAD_update();
void PAD_restore();
int DWI_free(void *);
void FILESYS_setmemcallbacks(void *(*)(const char *, int, int), int (*)(void *));
int FILESYS_init(int, int, int);
void FILESYS_restore();
void ASYNCFILE_init(int, int);
void ASYNCFILE_restore();
void FONT_restore();
void REAL_restore();
void MEM_restore();
int MEM_totalunused(int);
int MEM_largestunused(int);
void VMQuit();
}
namespace GlobalColorModifier { void Init(); }
namespace EALA { namespace Character { class Animation { public: static void Init(); }; } }
namespace GBALink { void Init(); void Update(); }
enum GcSwapDiscsMode { SwapInitial, SwapNext };
void CheckDiscDriveSyncTask(int, int);
int DVDSafeRead(DVDFileInfo *, void *, int, int);
int SwapDiscs(GcSwapDiscsMode);
bool LevelExistsOnCurrentDisc(int, int);
void GetLoadImageFileName(char *, int, int, int, int);
void BuildLoadingScreenFileName(char *, int, bool, bool, bool, int, int, int);
void InitRomFont();
void DrawMessage(int, int, const char *);
void WaitScreen();
void LUAInit();
void LUAShutdown();
void InitAILuaInterface();
void NightRunnerInit();
void NightRunnerLoop();
void TLT_Async_StartSystem();
int TLT_Async_LoadSystem();
void TLT_Init(int, int);
void Gameloop_LoadLevel(CStaticScreen *);
void Gameloop_Update(CStaticScreen *);
void Gameloop_Restart();
void Gameloop_Level_Epilogue();
void Gameloop_Shutdown();
void PlayDemoMovie_Reset();
void ClearTimer();
void SlowMOH_Stop();
unsigned char *CollisionTableEntry(EClsnId, EClsnId);
void MathLLAngleInit();
void MathFunSRandom(unsigned int);
void SoundDisable(bool);
void SoundInit(ESoundMode);
void SoundClose();
void SOUND_PauseAll(bool);
void MUSIC_Start(int, int, int);
extern CCamera g_camera;
extern CScene g_scene;
extern KEYMAP g_keymap[];
extern MATRIX4 identitymatrix4;
extern int g_beginEndNestLevel;
extern int g_bMPEndLevel;

// Alloc writes the result into the caller's handle and returns its address.
extern "C" CardHandle *AllocateCard(CardHandle *) __asm__("Alloc__11CMemoryCard");
inline CardHandle::CardHandle(Init) { AllocateCard(this); }

// Notes that a card scan reached a file. Its answer isn't read here.
class OnePassScanTask : public CMemoryCard::ScanTask {
  public:
    OnePassScanTask() : done(0) {}
    virtual ~OnePassScanTask() {}
    virtual void Execute(const char *, unsigned int);
    int done; // +0x04
};

static void InitCORE();
static void ShutdownCORE();
static void RestartGame();
void InitREAL();
void ShutdownREAL();
void RestoreCheats();
void GcDisplayLoadingScreen(const char *);

MohLoader::MohLoader(bool valid) {
    tvFormat = 0;
    unknown58 = 0;
    gameDataValid = valid;
    resetEnabled = 1;
    if (!valid) {
        memset(GameData(), 0, 0x321ec);
        ((char *)GameData())[0x31664] = 1;
        ((char *)GameData())[0x31665] = 16;
        ((char *)GameData())[0x3201c] = 1;
    }
}

MohLoaderGc *MohLoaderGc::m_pLoaderGc = 0;
LoaderPersistent *g_pPersistent = (LoaderPersistent *)0x80003100;
MohLoader *MohLoader::Instance() {
    return MohLoaderGc::InstanceGc();
}

void *MohLoader::GameData() {
    return MohLoaderGc::GameDataGc();
}

void MohLoaderGc::SetReturningFlag() {
    g_pPersistent->returningMagic = 0xc0de0bac;
}

void MohLoaderGc::ClearReturningFlag() {
    g_pPersistent->returningMagic = 0;
}

MohLoaderGc *MohLoaderGc::InstanceGc() {
    if (!m_pLoaderGc) {
        if (g_pPersistent->returningMagic != 0xc0de0bac) {
            g_pPersistent->gameDataMagic = 0;
            g_pPersistent->resetButtonPressed = 0;
        }
        bool valid = g_pPersistent->gameDataMagic == 0xc0de0101;
        m_pLoaderGc = new MohLoaderGc(valid);
    }
    return m_pLoaderGc;
}

MohLoaderGc::MohLoaderGc(bool valid) : MohLoader(valid) {
    resetRequested = 0;
}

void MohLoaderGc::Initialize() {
    DVDSetAutoFatalMessaging(1);
    tvFormat = VIGetTvFormat();
    OSGetResetButtonState();
    VIWaitForRetrace();
    OSGetResetButtonState();
    VIWaitForRetrace();
}

void MohLoaderGc::InitVideo() {
}

void *MohLoaderGc::GameDataGc() {
    return g_pPersistent->gameData;
}

void MohLoaderGc::ValidateGameData() {
    g_pPersistent->gameDataMagic = 0xc0de0101;
}

void MohLoaderGc::InvalidateGameData() {
    g_pPersistent->gameDataMagic = 0;
}

void MohLoaderGc::RequestReset() {
    resetRequested = 1;
}

int MohLoaderGc::WasResetButtonPressed() {
    return g_pPersistent->resetButtonPressed;
}

void MohLoaderGc::ResetButtonPressed(bool pressed) {
    g_pPersistent->resetButtonPressed = pressed;
}

bool MohLoaderGc::IsResetConsoleRequested() {
    if (OSGetResetButtonState()) {
        if (!WasResetButtonPressed())
            ResetButtonPressed(true);
    } else if (WasResetButtonPressed()) {
        ResetButtonPressed(false);
        InvalidateGameData();
        RequestReset();
    }
    CheckForControllerReset();
    return resetRequested && resetEnabled;
}

void MohLoaderGc::ResetConsole() {
    VISetBlack(1);
    VIFlush();
    VIWaitForRetrace();
    OSResetSystem(0, 0x80000000, 0);
}

void MohLoaderGc::CheckForControllerReset() {
    static int got_reset[4] = {0};
    static unsigned int reset_time[4] = {0};
    PAD_update();
    for (int i = 0; i < 4; ++i) {
        GCPADStatus pad = *PAD_getdataptr(i);
        if (pad.error == 0) {
            if ((pad.buttons & 0x1600) == 0x1600) {
                unsigned int now = OSGetTime() / (((BootClock *)0x80000000)->busClock / 4 / 1000);
                if (!got_reset[i])
                    reset_time[i] = now;
                if (now - reset_time[i] > 500) {
                    InvalidateGameData();
                    RequestReset();
                }
                got_reset[i] = 1;
            } else {
                got_reset[i] = 0;
            }
        }
    }
}

const char *ELF_STUB_NAME = "STUBRDVD.ELF";
int g_bCoopMultiplayer = 0;
int g_bInMultiplayerMode = 0;
int g_bTeamDM = 1;
int g_bBotsActive = 0;
int g_NumPlayers = 1;
int g_levelWeaponSetID = 1;
float g_mpTimeLimit = 0;
static int unknown_802c1b48 = 0;
CScreen *g_pScreen = &g_screen;

ShellManager g_Shell;
CPauseMenu g_PauseScreen;
CGameSettings g_GameSettings;
CardHandle g_hMemoryCard;
CStaticScreen g_StaticScreen;
CShippingCheats g_cheats;
CScreenEAGL g_screen((EScreenWidth)640, (EFrameFormat)2, (EDepthFormat)1);
GameFlowView g_GameFlow;

static unsigned char headerMem[4160];
void MohLoaderGc::LoadModule(const char *name) {
    ModuleImage *module = (ModuleImage *)(((unsigned int)headerMem + 31) & ~31);
    bool ok;
    do {
        DVDFileInfo file;
        int entry = DVDConvertPathToEntrynum(name);
        ok = entry != -1;
        if (ok) {
            ok = DVDFastOpen(entry, &file) != 0;
            if (ok) {
                if (DVDSafeRead(&file, module, 4096, 0) == 4096) {
                    const ModuleSection *section = (const ModuleSection *)((const char *)module + module->sectionTable);
                    int count = module->sectionCount;
                    for (int i = 0; i < count; i++) {
                        void *address = section->address;
                        int memorySize = section->memorySize;
                        int fileSize = (section->fileSize + 31) & ~31;
                        memset(address, 0, memorySize);
                        if (fileSize > 0) {
                            while (DVDSafeRead(&file, address, fileSize, section->fileOffset) != fileSize) {}
                        }
                        memorySize = (memorySize + 31) & ~31;
                        section++;
                        DCFlushRangeNoSync(address, memorySize);
                        ICInvalidateRange(address, memorySize);
                    }
                    PPCSync();
                }
            }
        }
        // The original always closes here, including the lookup and open failure paths.
        ok = DVDClose(&file) != 0;
        if (IsResetConsoleRequested())
            ResetConsole();
    } while (!ok);
    VISetBlack(1);
    VIFlush();
    VIWaitForRetrace();
    if (IsResetConsoleRequested())
        ResetConsole();
    PAD_restore();
    MEM_restore();
    GXAbortFrame();
    VIWaitForRetrace();
    OSResetSystem(2, 0x80000000, 0);
    SetReturningFlag();
    module->entry();
}

void MohLoaderGc::LoadModule(const void *image, unsigned long size) {
    const ModuleImage *module = (const ModuleImage *)image;
    if (module && size) {
        VISetBlack(1);
        VIFlush();
        VIWaitForRetrace();
        GXAbortFrame();
        VIWaitForRetrace();
        const ModuleSection *section = (const ModuleSection *)((const char *)module + module->sectionTable);
        int count = module->sectionCount;
        for (int i = 0; i < count; i++) {
            void *address = section->address;
            int memorySize = section->memorySize;
            int fileSize = (section->fileSize + 31) & ~31;
            memset(address, 0, memorySize);
            if (fileSize > 0)
                memcpy(address, (const char *)module + section->fileOffset, fileSize);
            memorySize = (memorySize + 31) & ~31;
            section++;
            DCFlushRangeNoSync(address, memorySize);
            ICInvalidateRange(address, memorySize);
        }
        PPCSync();
        OSResetSystem(2, 0x80000000, 0);
        SetReturningFlag();
        module->entry();
    }
}

void GcDisplayLoadingScreen(const char *name) {
    CSprite sprite(name, CSprite::SpriteLoadUnknown2);
    g_StaticScreen.DrawLoadingScreen(sprite);
}

void InitREAL() {
    CPU_detect();
    TIMER_init(100);
    THREAD_init();
    SYNCTASK_init();
    SYNCTASK_add(CheckDiscDriveSyncTask, -1, 0);
    PAD_init();
    SYNCTASK_del(PAD_update);
    FILESYS_setmemcallbacks(DWI_alloc, DWI_free);
    FILESYS_init(0, 1200, 0);
    ASYNCFILE_init(6, 0);
    CMoviePlayer::InitClass();
}

void ShutdownREAL() {
    ASYNCFILE_restore();
    FILESYS_restore();
    THREAD_restore();
    TIMER_restore();
    PAD_restore();
    FONT_restore();
    REAL_restore();
}

static void InitCORE() {
    LevelAllocationScope scope("InitCORE");
    SoundDisable(false);
    MohLoader::Instance()->Initialize();
    InitREAL();
    CScreen::Init();
    unsigned char black = 0;
    g_screen.SetCurrent();
    g_screen.SetClearColor(CColor(black, black, black, 255));
    g_screen.SetClear(false);
    MathLLAngleInit();
    MathFunSRandom(OSGetTick());
    Game::GetSingleton()->Init();
    g_GameSettings.Init();
    int mission = g_GameSettings.profile->saveData.mission;
    if (mission == 2 || mission == 4)
        MPSetup()->flags &= ~0x08000000;
    int shell = 0;
    if (g_GameSettings.profile->saveData.mission == 1)
        shell = g_GameSettings.profile->saveData.level == 16;
    if (!shell) {
        g_bInMultiplayerMode = (MPSetup()->flags >> 30) & 1;
        g_bCoopMultiplayer = (MPSetup()->flags >> 27) & 1;
        g_bTeamDM = (MPSetup()->flags >> 24) & 1;
        if (g_bInMultiplayerMode) {
            g_GameSettings.profile->wasLastGameSinglePlayer = 0;
            g_NumPlayers = MPSetup()->playerCount;
        } else if (g_bCoopMultiplayer) {
            g_GameSettings.profile->wasLastGameSinglePlayer = 0;
            g_NumPlayers = 2;
        } else {
            g_NumPlayers = 1;
        }
    }
    g_bBotsActive = g_bInMultiplayerMode && !g_bCoopMultiplayer;
    g_levelWeaponSetID = MPSetup()->weaponSet;
    g_inputMgr.Init();
    g_inputMgr.SetKeymap(0, g_keymap);
    EALA::Character::Animation::Init();
    GlobalColorModifier::Init();
    CDrawContextEAGL::InitClass();
    CCamera::InitClass();
    CCompartment::InitClass(&g_screen);
    CStaticMesh::InitClass(&g_screen);
    CSprite::InitClass(&g_screen);
    CAnimObject::InitClass(&g_screen);
    CPlayerObject::InitClass(&g_screen, &g_camera);
    CSkyBox::InitClass();
    CProjectileBullet::InitClass(&g_screen);
    CPSManager::Init(&g_screen, &g_scene);
    CLight::InitClass(&g_scene);
    CFont::InitClass(&g_screen);
    CSoldierObject::InitClass();
    CFader::Init();
    CDestructorQueue::Init();
    NightRunnerInit();
    g_StaticScreen.Init(g_pScreen);
    TLT_Async_StartSystem();
    while (TLT_Async_LoadSystem()) {
        SYNCTASK_run(0);
        THREAD_yieldticks(0);
    }
    SoundInit((ESoundMode)g_GameSettings.GetSoundModeValue(0));
}

static void ShutdownCORE() {
    CFont::ShutdownClass();
    CLight::ShutdownClass();
    CProjectileBullet::ShutdownClass();
    CSkyBox::ShutdownClass();
    CSprite::ShutdownClass();
    CCamera::ShutdownClass();
    CDrawContextEAGL::ShutdownClass();
    g_inputMgr.Shutdown();
    SoundClose();
    Game::GetSingleton()->DeInit();
    ShutdownREAL();
    g_screen.Shutdown();
}

static void RestartGame() {
    char filename[80];
    SCoreGameSettings *settings = g_GameSettings.profile;
    BuildLoadingScreenFileName(filename, settings->saveData.levelWon, g_GameFlow.startingMP, false,
                              g_GameFlow.levelIsShell, settings->saveData.mission, settings->saveData.level,
                              settings->language);
    MohLoaderGc *loader = (MohLoaderGc *)MohLoader::Instance();
    strncpy(loader->loadingScreen, filename, 79);
    VMQuit();
    {
        CardHandle empty;
        g_hMemoryCard = empty;
    }
    DVDFileInfo file;
    DVDFastOpen(DVDConvertPathToEntrynum(ELF_STUB_NAME), &file);
    int size = (file.length + 31) & ~31;
    void *image = DWI_allocalign("STUB", size, 64, 1280);
    DVDSafeRead(&file, image, size, 0);
    DVDClose(&file);
    ShutdownCORE();
    loader->LoadModule(image, size);
}

void TEMP_DisplayMessage(const char *first, const char *second, const char *third, const char *fourth) {
    CScreen *screen = CScreen::m_spScreen;
    int width = CScreen::m_sWidth;
    int height = CScreen::m_sHeight;
    bool clear = screen->GetClear();
    screen->SetClear(false);
    EAGL::RenderContext *context = EAGL::Device::Get()->GetCurrentRenderContext();
    EAGL::ViewPort *view = context->NewViewPort();
    // The original retains an ownership check even on this always-created path.
    bool ownsView = true;
    context->extensionData.EnableMotionBlur(0.0f, true);
    if (CScreen::m_sVideoMode == 1) {
        EAGL::Transform scale;
        scale.BuildScale(width * (1.0f / 640.0f), 1.0f, 1.0f, 1.0f);
        view->SetViewMatrix((const MATRIX4 &)scale);
    } else {
        view->SetViewMatrix(identitymatrix4);
    }
    view->SetShape(0.0f, 0.0f, width, height, 0.0f, 1.0f);
    view->SetOrthographicScreenSpace(0.0f, 1.0f);
    bool started = false;
    if (!g_beginEndNestLevel) {
        started = true;
        context->BeginFrame();
        ++g_beginEndNestLevel;
    }
    view->BeginView();
    view->ClearViewPort((EAGL::ClearFlags)7);
    EAGL::GeoPrimState state;
    state.extension.Use();
    if (CScreen::m_sVideoMode == 1) {
        Mtx44 projection;
        float left = (width - 660.0f) * 0.5f;
        C_MTXOrtho(projection, 0.0f, height, left, left + 660.0f, 0.0f, 1.0f);
        GXSetProjection(projection, GX_ORTHOGRAPHIC);
        GXSetCurrentMtx(GX_IDENTITY);
    }
    DrawMessage(width, 196, first);
    DrawMessage(width, 232, second);
    DrawMessage(width, 268, third);
    DrawMessage(width, 304, fourth);
    EAGL::TevStage::ResetToDefault();
    EAGL::GeoPrimStateExtension::gVertexFormat = 0;
    EAGL::GeoPrimStateExtension::gVertexDataType = 0;
    EAGL::GeoPrimStateExtension::gStateInitialized = false;
    state.extension.Use();
    view->EndView();
    WaitScreen();
    if (started) {
        context->EndFrame();
        --g_beginEndNestLevel;
    }
    if (ownsView)
        context->DeleteViewPort(view);
    for (int i = 0;; ++i) {
        CInputManager &input = g_inputMgr;
        if (i >= (unsigned char)input.GetNumPorts())
            break;
        input.SetFeedback(i, 0, 0, 0.0f, 0.0f);
        input.Update(1.0f);
    }
    SOUND_PauseAll(true);
    screen->SetClear(clear);
}

void DiscErrorCleared() {
    EAGL::RenderContext *context = EAGL::Device::Get()->GetCurrentRenderContext();
    bool started = false;
    CScreen *screen = CScreen::m_spScreen;
    bool clear = screen->GetClear();
    screen->SetClear(true);
    if (!g_beginEndNestLevel) {
        started = true;
        context->BeginFrame();
        ++g_beginEndNestLevel;
    }
    WaitScreen();
    WaitScreen();
    if (started) {
        context->EndFrame();
        --g_beginEndNestLevel;
    }
    screen->SetClear(clear);
    SOUND_PauseAll(false);
}

// Applies the saved cheats again when the last module left valid game data and the profile's cheat byte is set.
void RestoreCheats() {
    if (MohLoader::Instance()->gameDataValid) {
        if (*((unsigned char *)g_GameSettings.profile + 0x31664) == 1)
            g_GameSettings.InitCheatsFromOptions();
    }
}

void OnePassScanTask::Execute(const char *, unsigned int) {
    done = 1;
}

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
            g_mpTimeLimit = limit * 3596.4f;
        g_GameSettings.profile->ResetDMStats();
        MUSIC_Start(0, 500, 0);
        AmbientTrack_Select(GetStringCRC("DM_Amb"));
    }
    if (!restarting)
        g_GameSettings.StoreSaveData(false);
    g_scene.GetPlayer(0)->hud.Reset();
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
