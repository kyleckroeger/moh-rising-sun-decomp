// AI-assisted reconstruction from GR8E69 mainloop.cpp: loading a level and its opening movie, the update, the drawing, the
// restart and the shutdown of the game loop. See docs/GameLoop.md. Member names are inferred.

// The file's objects lie in the order of their first declarations, which the original's headers gave.
class CAnimObjectFactory;
class CBulletFactory;
class CWeaponFactory;
class CScene;
class CCamera;
class CViewport;
struct GameLoopView;
class CPlayerObject;
class CWorldObject;
extern CAnimObjectFactory g_AnimObjFactory;
extern CBulletFactory g_BulletFactory;
extern CWeaponFactory g_WeaponFactory;
extern CScene g_scene;
extern CCamera g_camera;
extern CViewport g_viewport;
extern CViewport g_mpViewports[7];
extern GameLoopView g_GameLoop;
extern CPlayerObject *g_pPlayers[4];
extern CWorldObject *g_pWorld;
extern CBulletFactory *g_pBulletFactory;
extern CWeaponFactory *g_pWeaponFactory;
extern int g_bMPEndLevel;
extern float g_countTickPlayDemoMovie;
extern int g_bAudioIsDone;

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
#include <stdio.h>
#include <string.h>
#include "AIBot.h"
#include "Camera.h"
#include "CameraShake.h"
#include "CharacterSkeleton.h"
#include "Color.h"
#include "Compartment.h"
#include "ConfigFile.h"
#include "DecalManager.h"
#include "DestructorQueue.h"
#include "DrawContext.h"
#include "EAGLLoader.h"
#include "EAGLMaterial.h"
#include "Fader.h"
#include "Fog.h"
#include "FrameSound.h"
#include "Game.h"
#include "GameLoop.h"
#include "GameSettings.h"
#include "GameSettingsViews.h"
#include "HeadsUpDisplay.h"
#include "LevelAllocationScope.h"
#include "LevelFactories.h"
#include "LevelPlayer.h"
#include "Light.h"
#include "ListenerDirection.h"
#include "LoopScreen.h"
#include "Viewport.h"
#include "MatrixProduct.h"
#include "MotionBlur.h"
#include "MovieLoad.h"
#include "NPCVocal.h"
#include "Objectives.h"
#include "ParticleClock.h"
#include "PauseMenu.h"
#include "PlayerMatrixInit.h"
#include "SceneNode.h"
#include "Screen.h"
#include "Shell.h"
#include "ShellManager.h"
#include "SkyBox.h"
#include "SoundManager.h"
#include "TevStage.h"
#include "Thread.h"
#include "Toilet.h"
#include "WorldObject.h"
#include "Projector.h"
// No header has this class yet.
namespace EALA { namespace Character { class Animation { public: static void Update(); static void Shutdown(); }; } }

extern "C" void THREAD_yieldticks(int);
void TLT_Async_Start();
int TLT_Async_Load();
float TLT_Async_PercentComplete();
const char *TLT_Async_CurrentFilename();
extern "C" void SYNCTASK_run(int);
void SetupSpecificHeap(void *, int);
void ReleaseSpecificHeap();
void TLT_ForceLoadFileNormalLocked(bool);
void StartupSubtitles();
int BSSendMessage(unsigned short, BSObject *, TriggerObject *, BSObject *, void *);
void BSUtilInitScriptingSystem(bool);
void RestartPlayer(CPlayerObject *, bool, unsigned char);
void FindPlayerStartTriggerAndCreatePlayer(int, unsigned int);
void TLT_UnLoadLevelRelocationFile();
void BotRestart();
void BSUtilShutdownScriptingSystem();
void UnloadLevelSoundModules();
void ShutdownSubtitles();
void TLT_Shutdown();
void SoundQuickRestart();
void TLT_LoadFileNormal_UnLock();
extern "C" int ScreenshotIsActive();
void BSUtilUpdate(float);
void SlowMOH_Update(float &);
void UpdateSubtitles(float);
void SoundSync();
void RestartSubtitles();
void SoundSetMasterVolume(int);
void LoadOneShotSound(int, int, int);
extern "C" float sqrtf(float);
void SetLandmarkStampString(const char *);
void SetTimeStampString(const char *);
void UpdateXFilesText(float);
extern KEYMAP g_config_keymap[4][64];
extern const float DEFAULT_FOV;
extern int g_NumPlayers;
extern int g_bInMultiplayerMode;
extern CBotMan g_BotMan;
extern float g_mpTimeLimit;
extern int g_OneShotLoadState;
extern int g_bCoopMultiplayer;
extern PopUpMessageHandler *g_pPopUpMessageHandler;

// This file's own functions.
void LoadLevelSettings();
void WaitScreen();
void PlayDemoMovie_Reset();
bool TLT_FileExists(const char *);
void PlayDemoMovie_Update(float, CStaticScreen *);
void UpdateCameras(float);
void Gameloop_Draw(float);
void Gameloop_LoadLevel_Fixup_Phase02();
void Gameloop_LoadLevel_Fixup_Phase03();
void Gameloop_LoadLevel_Fixup_Phase04();
void Gameloop_LoadLevel_Fixup_Phase05();
void Gameloop_LoadLevel_Fixup_Phase08();
void Gameloop_LoadLevel_Fixup_Phase09();
void Gameloop_LoadLevel_Fixup_Phase06();
void Gameloop_LoadLevel_Fixup_Phase07();
void Gameloop_LoadLevel_Fixup_Phase10();
void Gameloop_LoadLevel_Fixup_Animation();
void Gameloop_LoadLevel_Fixup_Phase11();

static int g_bBeginMPEndGameFadeOut = 1;
static float g_MPShowScoreTimer = 1.0f;
float g_frameDel = 1.0f;
float g_numTicks = 0.0f;
int g_StopSimulation = 0;
int g_idSet[4] = {0, 1, 2, 3};
static unsigned char g_iActiveViewPort = 0xf0;
static int g_LoopState = 0;
static int g_bGameLoopDrawNeedsWait = 0;
FixupCallback g_FixupCallbacks[11] = {
    {1, Gameloop_LoadLevel_Fixup_Phase02},
    {1, Gameloop_LoadLevel_Fixup_Phase03},
    {1, Gameloop_LoadLevel_Fixup_Phase04},
    {1, Gameloop_LoadLevel_Fixup_Phase05},
    {1, Gameloop_LoadLevel_Fixup_Phase08},
    {1, Gameloop_LoadLevel_Fixup_Phase09},
    {1, Gameloop_LoadLevel_Fixup_Phase06},
    {1, Gameloop_LoadLevel_Fixup_Phase07},
    {1, Gameloop_LoadLevel_Fixup_Phase10},
    {1, Gameloop_LoadLevel_Fixup_Animation},
    {1, Gameloop_LoadLevel_Fixup_Phase11},
};
CDrawContext *g_pDrawContext = 0;
int g_logicalFrameNum = 0;
int g_bCoopFullscreen = 0;
float g_autoPlayDemoMovie = 0.0f;

CAnimObjectFactory g_AnimObjFactory;
CBulletFactory g_BulletFactory;
CWeaponFactory g_WeaponFactory;
CScene g_scene;
CCamera g_camera;
CViewport g_viewport(0, 0, 640, 448);
CViewport g_mpViewports[7] = {};
GameLoopView g_GameLoop;
CPlayerObject *g_pPlayers[4];
CWorldObject *g_pWorld;
CBulletFactory *g_pBulletFactory;
CWeaponFactory *g_pWeaponFactory;
int g_bMPEndLevel;
float g_countTickPlayDemoMovie;
int g_bAudioIsDone;

void PlayDemoMovie_Reset() {
    if (g_autoPlayDemoMovie != 0.0f)
        g_countTickPlayDemoMovie = 1800.0f;
    else
        g_countTickPlayDemoMovie = 0.0f;
    g_autoPlayDemoMovie = 0.0f;
}

void PlayDemoMovie_Update(float elapsed, CStaticScreen *screen) {
    if (g_inputMgr.GetInputAnyDevice()) {
        PlayDemoMovie_Reset();
        if (screen->intro == LegalIntro)
            screen->intro = LevelIntro;
    } else {
        g_countTickPlayDemoMovie += elapsed;
        if (!(g_countTickPlayDemoMovie < 5400.0f) && screen->intro == LegalIntro) {
            g_autoPlayDemoMovie = 1.0f;
            g_GameFlow.startingMP = 1;
        } else if (!(g_countTickPlayDemoMovie < 1800.0f) && g_GameFlow.levelIsShell) {
            if (g_Shell.engine->checkMovieDemoScreen) {
                g_Shell.PlayMovie(&g_Shell.movies.demo, true);
                g_inputMgr.Update(elapsed);
            }
            PlayDemoMovie_Reset();
        }
    }
}

void Gameloop_Progress(float progress, char *label) {
    if (progress != 0.0f)
        g_GameLoop.progress = progress;
    if (label)
        g_GameLoop.label = label;
}

// GetFrameCount returns the logical frame number.
unsigned int GetFrameCount() { return g_logicalFrameNum; }

// Stand-in: a removed function between Gameloop_Progress and LoadLevelSettings converted an integer to a float. Only the
// constant of that conversion is left, in front of LoadLevelSettings' own. Its name and work are unknown.
float RemovedFunction(int i) { return i; }

static inline EAGL::RenderContextExtension &CurrentExtension() {
    return EAGL::Device::Get()->GetCurrentRenderContext()->extensionData;
}

static inline void FogColour(CFog &fog, CColor c) {
    fog.colour = c;
    EAGL::Colour packed;
    unsigned int a = (c.a >> 1);
    unsigned int b = (c.b >> 1);
    unsigned int g = (c.g >> 1);
    unsigned int r = (c.r >> 1);
    packed.packed = (r << 24) | (g << 16) | (b << 8) | a;
    CurrentExtension().SetFogColour(packed);
}

static inline void ReadColour(LevelFileContentsStruct_ *level, int index, CColor &colour) {
    colour.r = level->data[index]->value;
    colour.g = level->data[index + 1]->value;
    colour.b = level->data[index + 2]->value;
}

static inline void ReadDirection(LevelFileContentsStruct_ *level, int index, CVector3 &direction) {
    direction.Set(level->data[index]->scalar, level->data[index + 1]->scalar, level->data[index + 2]->scalar);
    float length = sqrtf(direction.LengthSquared());
    if (length != 0.0f)
        direction *= 1.0f / length;
}

void LoadLevelSettings() {
    LevelFileContentsStruct_ *level = TLT_FindNextResourceByType((TLTResourceID)27, 0);
    if (!g_GameSettings.GetCurrentSavePointID()) {
        if (level->data[101]->count > 1) {
            for (unsigned int i = 0; i < 4; ++i)
                g_GameSettings.SetCurrentCompartmentID(i, 0);
        }
        for (int i = 0; i < level->data[101]->count; ++i)
            g_GameSettings.SetCurrentCompartmentID(i, level->data[101]->values[i]);
    }
    float nearClip = level->data[5]->scalar;
    float farClip = level->data[6]->scalar;

    int mission = g_GameSettings.profile->saveData.mission - 1;
    int stage = g_GameSettings.profile->saveData.level - 1;
    int index = mission <= 1 ? mission * 10 + stage : 11;
    const char *location = g_pPopUpMessageHandler->tables[0].GetString(226 + index);
    const char *time = g_pPopUpMessageHandler->tables[0].GetString(238 + index);
    SetLandmarkStampString(location);
    SetTimeStampString(time);
    g_GameSettings.profile->saveData.unknownBits = level->data[70]->value;
    for (int i = 0; i < g_NumPlayers; ++i) {
        CCamera &camera = g_pPlayers[i]->camera;
        camera.nearClip = nearClip;
        camera.farClip = farClip;
        camera.cameraToClipValid = 0;
        camera.worldToClipValid = 0;
        camera.field_160 = 1;
    }

    CColor colour;
    CFog &fog = g_fog;
    ReadColour(level, 8, colour);
    CurrentExtension().SetFogEnable(false);
    FogColour(fog, colour);
    float start = level->data[11]->scalar;
    fog.start = start;
    fog.SetW();
    CurrentExtension().SetFogStart(start);
    float end = level->data[12]->scalar;
    fog.end = end;
    fog.SetW();
    CurrentExtension().SetFogEnd(end);
    ReadColour(level, 13, colour);
    g_screen.SetClearColor(colour);

    // Only slots 1 through 3 have explicit XYZ values in this routine.
    CVector3 direction;
    float intensity;
    ReadColour(level, 19, colour);
    intensity = level->data[22]->scalar;
    CLight::SetDefaultLight((CLight::EDefaultLights)0, direction, colour, intensity);
    ReadColour(level, 26, colour);
    ReadDirection(level, 23, direction);
    intensity = level->data[29]->scalar;
    CLight::SetDefaultLight((CLight::EDefaultLights)1, direction, colour, intensity);
    ReadColour(level, 33, colour);
    ReadDirection(level, 30, direction);
    intensity = level->data[36]->scalar;
    CLight::SetDefaultLight((CLight::EDefaultLights)2, direction, colour, intensity);
    ReadColour(level, 40, colour);
    ReadDirection(level, 37, direction);
    intensity = level->data[43]->scalar;
    CLight::SetDefaultLight((CLight::EDefaultLights)3, direction, colour, intensity);
}

int Gameloop_QueryState() { return g_LoopState; }

void LoadLevelPlayMovie_ForegroundThread() {
    int state = g_GameLoop.state;
    switch (state) {
    default:
    case 0:
        state = 1;
        break;
    case 1:
        TLT_Async_Start();
        state = 2;
        break;
    case 2: {
        float percent = TLT_Async_PercentComplete();
        const char *label = TLT_Async_CurrentFilename();
        Gameloop_Progress(percent * 0.6f, (char *)label);
        if (!TLT_Async_Load())
            state = 3;
        break;
    }
    case 3: {
        // Leave background entries to the worker. This table has no foreground entries.
        int index = g_GameLoop.fixup;
        int count = 11;
        if (index >= count)
            state = 4;
        else if (!g_FixupCallbacks[index].background) {
            g_FixupCallbacks[index].run();
            ++index;
        }
        g_GameLoop.fixup = index;
        Gameloop_Progress((float)index / (float)count * 0.2f + 0.6f, 0);
        break;
    }
    case 4: {
        float initial = 0.0f;
        if (g_pWorld->requests.size() > 0) {
            ((ISceneNode *)g_pWorld)->BeginUpdate(1.0f);
            float percent = g_pWorld->compartmentCount ?
                g_pWorld->progress / (float)(g_pWorld->compartmentCount * 3) : initial;
            Gameloop_Progress(percent * 0.2f + 0.8f, "Compartments");
        } else {
            state = 5;
        }
        break;
    }
    case 5:
        break;
    }
    g_GameLoop.state = state;
}

void LoadLevelPlayMovie_BackgroundThread(ThreadJob &) {
    while (g_GameLoop.state != 5) {
        if (g_GameLoop.state == 3) {
            int index = g_GameLoop.fixup;
            int count = 11;
            if (index < count && g_FixupCallbacks[index].background) {
                g_FixupCallbacks[index++].run();
                g_GameLoop.fixup = index;
            }
        }
        THREAD_yieldticks(20);
    }
}

bool MovieCallBack(CMoviePlayer *movie) {
    if (movie->allowSkip) {
        g_inputMgr.Update(1.0f);
        // Recheck the device count after each pair of button tests.
        CInputManager *input;
        for (int i = 0; i < (input = &g_inputMgr)->GetDeviceCount(); ++i)
            if (input->GetValue(i, 112) || input->GetValue(i, 119))
                return false;
    }
    return true;
}

bool LoadLevelPlayMovie_ForegroundThread_MovieCallBack(CMoviePlayer *movie) {
    LoadLevelPlayMovie_ForegroundThread();
    return MovieCallBack(movie);
}

void Gameloop_WaitLoadLevelStart(CStaticScreen *) {
    g_bAudioIsDone = 0;
    while (!g_bAudioIsDone) {
        SYNCTASK_run(0);
        THREAD_yieldticks(1);
        LoadLevelPlayMovie_ForegroundThread();
    }
}

void Gameloop_WaitLoadLevelDone(CStaticScreen *screen, bool draw, void *heap, int size) {
    if (g_GameLoop.state != 5) {
        if (draw) {
            SetupSpecificHeap(heap, size);
            TLT_ForceLoadFileNormalLocked(true);
            screen->DrawScreens();
            TLT_ForceLoadFileNormalLocked(false);
            ReleaseSpecificHeap();
        }
        while (g_GameLoop.state != 5) {
            SYNCTASK_run(0);
            THREAD_yieldticks(1);
            LoadLevelPlayMovie_ForegroundThread();
            screen->DrawLoadingProgress(g_GameLoop.progress, g_GameLoop.label);
        }
    }
}

void Gameloop_GetIntroMovieInfo(EPlayIntroMovie intro, char *movie, char *text, char *time) {
    *movie = 0;
    *text = 0;
    *time = 0;
    if (intro == LevelIntro) {
        CGameSettings &settings = g_GameSettings;
        sprintf(movie, "%s", settings.movies.introMovie);
        sprintf(text, "%s", settings.movies.introText);
        sprintf(time, "%s", settings.movies.introTime);
    } else {
        CConfigFile config("data\\game.cfg");
        if (config.SetSection("game")) {
            if (intro == LegalMovie) {
                config.AsString("legal_movie", movie, 64);
                config.AsString("legal_text", text, 64);
                config.AsString("legal_time", time, 64);
            } else {
                config.AsString("legal_intro_movie", movie, 64);
                config.AsString("legal_intro_text", text, 64);
                config.AsString("legal_intro_time", time, 64);
            }
        }
    }
}

void Gameloop_LoadLevelPlayIntroMovie(CStaticScreen *screen) {
    Game::GetSingleton()->GetBackgroundThread()->Add(LoadLevelPlayMovie_BackgroundThread, 0, -3, 0, 0);
    if (g_GameSettings.GetCurrentSavePointID()) {
        Gameloop_WaitLoadLevelDone(screen, true, 0, 0);
        return;
    }
    EPlayIntroMovie intro = screen->intro;
    char movie[64], text[64], time[64];
    Gameloop_GetIntroMovieInfo(intro, movie, text, time);
    char *extension = strrchr(movie, '.');
    if (extension)
        strcpy(extension, ".MAD");
    if (!TLT_FileExists(movie)) {
        Gameloop_WaitLoadLevelDone(screen, false, 0, 0);
        return;
    }
    CMoviePlayer player;
    bool duringLoad = false;
    switch (intro) {
    case LevelIntro:
        duringLoad = g_GameSettings.movies.movieLoad;
        break;
    // Both legal cases disable skipping. Separate arms preserve the switch layout.
    case LegalMovie:
        duringLoad = true;
        player.allowSkip = false;
        break;
    case LegalIntro:
        duringLoad = true;
        player.allowSkip = false;
        break;
    }
    if (duringLoad)
        Gameloop_WaitLoadLevelStart(screen);
    SCoreGameSettings *settings = g_GameSettings.profile;
    if (settings->profiles[settings->profileIndex[0]].languageSelected)
        player.SetupSubtitle(false, text, g_GameSettings.movies.movieFont,
                             g_GameSettings.movies.movieBack, time, settings->language);
    int size = g_GameSettings.movies.movieMemory;
    void *heap = 0;
    // Borrow can change size. Keep the original zero test for Return.
    bool noHeap = size == 0;
    if (!noHeap)
        heap = g_pWorld->Borrow(size);
    if (duringLoad)
        player.PlayMovie(heap, size, movie, LoadLevelPlayMovie_ForegroundThread_MovieCallBack);
    Gameloop_WaitLoadLevelDone(screen, true, heap, size);
    if (!duringLoad)
        player.PlayMovie(heap, size, movie, MovieCallBack);
    if (!noHeap)
        g_pWorld->Return();
}

// First player data starts eight bytes into multiplayer setup.
// Narrow view of the controller byte in the 20-byte slots.
struct ControllerSlot {
    unsigned char unknown_00[15];
    signed char port;
    unsigned char view; // +0x10, used in Phase07.
    unsigned char unknown_11[3];
};
void Gameloop_SetupControllers() {
    if (g_bInMultiplayerMode) {
        for (int i = 0; i < g_NumPlayers; ++i) {
            int offset = 8 + i * sizeof(ControllerSlot);
            g_inputMgr.SetController(i, ((ControllerSlot *)((char *)MPSetup() + offset))->port);
            g_inputMgr.SetKeymap(i, g_config_keymap[i]);
            g_GameSettings.InitControllerFromOptions(i);
        }
    } else if (g_bCoopMultiplayer) {
        for (int i = 0; i < 2; ++i) {
            unsigned char profile = g_GameSettings.profile->profileIndex[(unsigned char)i];
            g_inputMgr.SetController(i, ((ControllerSlot *)((char *)MPSetup() + 8))[profile].port);
            g_inputMgr.SetKeymap(i, g_config_keymap[i]);
            g_GameSettings.InitControllerFromOptions(i);
        }
    }
}

void Gameloop_LoadLevel(CStaticScreen *screen) {
    LevelAllocationScope scope("Gameloop_LoadLevel");
    if (!g_pDrawContext)
        g_pDrawContext = g_screen.NewDrawContext(g_camera, g_viewport);
    StartupSubtitles();
    Gameloop_SetupControllers();
    g_pWorld = new ("source/game_logic/mainloop.cpp:1281") CWorldObject;
    g_GameLoop.fixup = 0;
    g_GameLoop.state = 0;
    Gameloop_LoadLevelPlayIntroMovie(screen);
    BSSendMessage(357, 0, 0, 0, 0);
    g_logicalFrameNum = 0;
}

void Gameloop_AcquireCompartments(bool flag) {
    CWorldObject::SAcquireSet request;
    for (unsigned int i = 0; i < 4; ++i)
        request.compartments[i] = g_GameSettings.GetCurrentCompartmentID(i);
    g_pWorld->Acquire(request, true, flag);
}

void Gameloop_LoadLevel_Fixup_Phase02() {
    Gameloop_Progress(0.0f, "Shell");
    LevelAllocationScope scope("Shell");
    if (g_GameFlow.levelIsShell)
        g_Shell.Startup("shell.fng");
    else
        g_PauseScreen.Init();
}

void Gameloop_LoadLevel_Fixup_Phase03() {
    Gameloop_Progress(0.25f, "Objects");
    LevelAllocationScope scope("Objects");
    g_AnimObjFactory.Init();
    CStaticObjectFactory::Init();
}

void Gameloop_LoadLevel_Fixup_Phase04() {
    Gameloop_Progress(0.0f, "Effects");
    LevelAllocationScope scope("Effects");
    CPSManager::InitDefs();
    CProjector::InitClass(&g_scene);
    CGlare::InitClass();
    CDecalManager::GetSingleton();
}

void Gameloop_LoadLevel_Fixup_Phase05() {
    Gameloop_Progress(0.0f, "Weapons");
    LevelAllocationScope scope("Weapons");
    g_BulletFactory.Init();
    g_WeaponFactory.Init();
    g_pWeaponFactory = &g_WeaponFactory;
    g_pBulletFactory = &g_BulletFactory;
}

void Gameloop_LoadLevel_Fixup_Phase06() {
    Gameloop_Progress(0.0f, "AI");
    LevelAllocationScope scope("AI");
    g_Objectives.Reset();
    AI::Initialize();
    BSUtilInitScriptingSystem(false);
}

static inline void SetupClip(CCamera &camera) {
    camera.nearClip = 0.4f;
    camera.farClip = 200.0f;
    camera.cameraToClipValid = 0;
    camera.worldToClipValid = 0;
    camera.field_160 = 1;
}

void Gameloop_LoadLevel_Fixup_Phase07() {
    Gameloop_Progress(0.0f, "Player");
    LevelAllocationScope scope("Player");
    if (g_bInMultiplayerMode) {
        float width = CScreen::m_sWidth;
        float height = CScreen::m_sHeight;
        g_mpViewports[0].SetRect(0, 0, width, height * 0.5f);
        g_mpViewports[1].SetRect(0, height * 0.5f, width, height);
        g_mpViewports[2].SetRect(0, 0, width * 0.5f, height * 0.5f);
        g_mpViewports[3].SetRect(width * 0.5f, 0, width, height * 0.5f);
        g_mpViewports[4].SetRect(0, height * 0.5f, width * 0.5f, height);
        g_mpViewports[5].SetRect(width * 0.5f, height * 0.5f, width, height);
        g_mpViewports[6].SetRect(0, 0, width, height);
        g_mpViewports[0].SetView(0);
        g_mpViewports[1].SetView(1);
        g_mpViewports[2].SetView(0);
        g_mpViewports[3].SetView(1);
        g_mpViewports[4].SetView(2);
        g_mpViewports[5].SetView(3);
        g_mpViewports[6].SetView(0);
        g_iActiveViewPort = 0xf0;
        for (int i = 0; i < g_NumPlayers; ++i) {
            g_pPlayers[i] = new CPlayerObject;
            g_pPlayers[i]->Init();
            g_pPlayers[i]->playerIndex = i;
            int offset = 8 + i * sizeof(SMPPlayerSlot);
            SMPPlayerData *data = (SMPPlayerData *)((char *)MPSetup() + offset);
            // A 20-byte stride separates data records. The view byte follows the 16-byte payload.
            unsigned char *view = (unsigned char *)MPSetup() + offset + sizeof(SMPPlayerData);
            g_pPlayers[i]->viewWord = *view;
            g_iActiveViewPort |= 1 << *view;
            g_pPlayers[i]->hud.player = g_pPlayers[i];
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
        // The original complements the occupied mask, shifts it, then maps 4 to 3.
        g_iActiveViewPort = (unsigned char)~g_iActiveViewPort >> 1;
        if (g_iActiveViewPort == 4)
            --g_iActiveViewPort;
        BSSendMessage(334, 0, 0, 0, 0);
    } else {
        g_pPlayers[0] = new CPlayerObject;
        g_pPlayers[0]->Init();
        g_pPlayers[0]->playerIndex = 0;
        g_scene.AddPlayer(g_pPlayers[0]);
        g_pPlayers[0]->viewWord = 0;
        g_pPlayers[0]->hud.player = g_pPlayers[0];
        FindPlayerStartTriggerAndCreatePlayer(0, g_GameSettings.GetCurrentSavePointID());
    }
    for (int i = 0; i < g_NumPlayers; ++i) {
        CCamera &camera = g_pPlayers[i]->camera;
        SetupClip(camera);
        float angle = DEFAULT_FOV * 0.017453294f;
        camera.SetPerspective(angle, angle * CCamera::ASPECT_4x3);
        g_scene.SetCamera(&camera);
    }
    if (!g_bInMultiplayerMode && !g_bCoopMultiplayer) {
        CCamera &camera = g_camera;
        SetupClip(camera);
        float angle = DEFAULT_FOV * 0.017453294f;
        camera.SetPerspective(angle, angle * CCamera::ASPECT_4x3);
        g_scene.SetCamera(&camera);
    }
}

void Gameloop_LoadLevel_Fixup_Phase08() {
    Gameloop_Progress(0.0f, "Skybox");
    LevelAllocationScope scope("Skybox");
    g_scene.SetSkyBox(CSkyBox::CreateInstance(g_screen));
}

void Gameloop_LoadLevel_Fixup_Phase09() {
    Gameloop_Progress(0.0f, "Unload Relocation");
    LevelAllocationScope scope("Unload Relocation");
    TLT_UnLoadLevelRelocationFile();
}

void Gameloop_LoadLevel_Fixup_Phase10() {
    Gameloop_Progress(0.0f, "World");
    LevelAllocationScope scope("World");
    LoadLevelSettings();
    Gameloop_AcquireCompartments(false);
    g_scene.SetWorld(g_pWorld);
}

// This callback is a single return in GR8E69.
void Gameloop_LoadLevel_Fixup_Phase11() {}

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

static inline void PlayOutro(CGameSettings &config, bool credits) {
    char *movie = credits ? config.movies.creditsMovie : config.movies.outroMovie;
    if (!movie)
        return;
    char *extension = strrchr(movie, '.');
    if (extension)
        strcpy(extension, ".MAD");
    if (credits && !config.movies.creditsMovie[0])
        return;
    if (!TLT_FileExists(movie))
        return;
    CMoviePlayer player;
    SCoreGameSettings *settings = config.profile;
    if (settings->profiles[settings->profileIndex[0]].languageSelected)
        player.SetupSubtitle(false,
                             credits ? config.movies.creditsText : config.movies.outroText,
                             config.movies.movieFont,
                             config.movies.movieBack,
                             credits ? config.movies.creditsTime : config.movies.outroTime, settings->language);
    g_pWorld->ReleaseAll();
    int size = -1;
    void *heap = g_pWorld->Borrow(size);
    player.PlayMovie(heap, size, movie, MovieCallBack);
    g_pWorld->Return();
}

static inline void ShowOutro(bool multiplayer) {
    if (g_PauseScreen.paused)
        g_PauseScreen.UnpauseGame();
    do {
        g_Shell.Process(20);
        g_PauseScreen.Update(1.0f);
    } while (g_PauseScreen.paused);
    g_PauseScreen.unknown_4 = 1;
    g_PauseScreen.DoGameloop(multiplayer ? "MPOutro.fng" : "Outro.fng");
}

void Gameloop_Level_Epilogue() {
    SoundQuickRestart();
    g_PauseScreen.unknown_14 = 0;
    for (int i = 0; i < 20; ++i)
        g_Shell.Process(20);
    WaitScreen();
    WaitScreen();
    WaitScreen();
    TLT_LoadFileNormal_UnLock();
    if (g_GameSettings.profile->saveData.levelWon && !g_GameFlow.startingMP) {
        if (!g_bInMultiplayerMode) {
            g_GameSettings.DoBeatTheLevelDuties(g_GameSettings.profile->saveData.level);
            PlayOutro(g_GameSettings, false);
            PlayOutro(g_GameSettings, true);
        }
        if (g_bInMultiplayerMode) {
            if (!g_PauseScreen.restartPending)
                ShowOutro(true);
        } else {
            ShowOutro(false);
        }
        g_Objectives.Reset();
    }
    g_PauseScreen.unknown_14 = 1;
}

void UpdateCameras(float dt) {
    for (int i = 0; i < g_NumPlayers; ++i) {
        CPlayerObject *player = g_scene.GetPlayer(i);
        CCamera *camera = &player->camera;
        const CMatrix &local = player->cameraMatrix;
        CMatrix world;
        ((ISceneNode *)player)->GetTMLocalToWorld(world);
        CMatrix result;
        MultiplyRows(result.row, local, world);
        camera->SetTMLocalToWorld(result);
        camera->Orthonormalize();
        float angle = player->fov * 0.017453294f;
        if (g_NumPlayers == 2) {
            if (g_bCoopFullscreen) {
                camera->SetPerspective(angle, angle * CCamera::ASPECT_4x3);
            } else if ((g_GameSettings.profile->field_32074 & 0x10000000) && !g_bInMultiplayerMode) {
                camera->SetPerspective(angle * 0.5f, angle * CCamera::ASPECT_4x3);
            } else {
                float x = g_mpViewports[0].width / (int)CScreen::m_sWidth;
                float y = g_mpViewports[0].height / CScreen::m_sHeight;
                camera->SetPerspective(x * angle, y * angle * CCamera::ASPECT_4x3);
            }
        } else {
            camera->SetPerspective(angle, angle * CCamera::ASPECT_4x3);
        }
        camera->AttemptUpdate(dt);
    }
}

static inline void ClearLinks(void *node) {
    NodeLinks *links = (NodeLinks *)node;
    links->field18 = links->field1c = 0;
}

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
    while (g_pWorld->requests.size() > 0 || g_OneShotLoadState == 1) {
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

static inline void SetView(int player) {
    if (g_NumPlayers == 2)
        g_viewport = g_mpViewports[player];
    else if (g_NumPlayers == 1)
        g_viewport = g_mpViewports[6];
    else
        g_viewport = g_mpViewports[g_scene.GetPlayer(player)->viewWord + 2];
}

static inline void PrepareView(CCamera &camera, CViewport &vp) {
    camera.frustum.Set(camera, g_screen, vp);
    camera.frustum.Transform(camera.localToWorld);
    g_pDrawContext->SetCamera(camera);
    g_pDrawContext->SetViewport(vp);
}

static inline void BeginScene(CCamera &camera) {
    g_scene.SetCamera(&camera);
    PrepareView(camera, g_viewport);
    g_pDrawContext->BeginDraw(true);
    g_scene.Draw(*g_pDrawContext, g_fog);
}

inline void CFog::Enable(bool enable) {
    EAGL::Device::Get()->GetCurrentRenderContext()->extensionData.SetFogEnable(enable);
}

static inline void DrawLetterbox(int i, float dt) {
    if (g_scene.GetPlayer(i)->hud.letterboxState && g_inputMgr.IsReady(i))
        g_scene.GetPlayer(i)->hud.Draw(dt);
}

static inline void SetWon(CGameSettings &settings, bool won) {
    settings.profile->saveData.levelWon = won;
}

static inline int IsPaused(const CPauseMenu &menu) {
    return menu.paused;
}

void Gameloop_Draw(float dt) {
    if (g_bGameLoopDrawNeedsWait)
        WaitScreen();
    g_bGameLoopDrawNeedsWait = 1;
    g_fog.Enable(true);
    if (g_bInMultiplayerMode) {
        if (g_bCoopFullscreen || IsPaused(g_PauseScreen)) {
            g_viewport = g_mpViewports[6];
            g_viewport.SetRect(g_viewport.left, g_viewport.top, g_viewport.right, g_viewport.bottom);
            int i = 0;
            if (IsPaused(g_PauseScreen))
                i = (signed char)g_PauseScreen.controllingPlayer;
            CPlayerObject *player = g_scene.GetPlayer(i);
            g_viewport.SetView(player->viewWord);
            CCamera &camera = player->camera;
            if (IsPaused(g_PauseScreen)) {
                float fov = player->fov * 0.0174532942f;
                camera.SetPerspective(fov, fov * CCamera::ASPECT_4x3);
            }
            BeginScene(camera);
            g_pDrawContext->EndDraw();
        } else {
            for (int i = 0; i < g_NumPlayers; ++i) {
                SetView(i);
                CPlayerObject *player = g_scene.GetPlayer(i);
                BeginScene(player->camera);
                g_pDrawContext->EndDraw();
            }
        }
    } else {
        CPlayerObject *player = g_scene.GetPlayer(0);
        BeginScene(player->camera);
    }
    if (!g_bInMultiplayerMode && !g_bCoopMultiplayer)
        g_pDrawContext->EndDraw();
    g_fog.Enable(false);

    if (g_bInMultiplayerMode || g_bCoopMultiplayer) {
        if (g_bCoopFullscreen) {
            if (g_bCoopMultiplayer)
                g_viewport = g_mpViewports[2];
            else
                g_viewport = g_mpViewports[6];
            g_screen.GetOrthographicDrawContext()->SetViewport(g_viewport);
            g_screen.GetOrthographicDrawContext()->BeginDraw(false);
            DrawLetterbox(0, dt);
            g_screen.GetOrthographicDrawContext()->EndDraw();
        } else {
            for (int i = 0; i < g_NumPlayers; ++i) {
                SetView(i);
                g_screen.GetOrthographicDrawContext()->SetViewport(g_mpViewports[6]);
                g_screen.GetOrthographicDrawContext()->BeginDraw(false);
                CViewport saved = g_viewport;
                if (!g_GameFlow.levelIsShell && !IsPaused(g_PauseScreen)) {
                    if (g_inputMgr.IsReady(i)) {
                        g_scene.GetPlayer(i)->hud.Draw(dt);
                        if (g_NumPlayers == 3 && i == 2) {
                            g_viewport = g_mpViewports[g_iActiveViewPort + 2];
                            g_scene.GetPlayer(0)->hud.DrawFragCount(true, false);
                        }
                    }
                } else {
                    DrawLetterbox(i, dt);
                }
                g_viewport = saved;
                g_pPopUpMessageHandler->PopUpMessageHandler_Loop(dt);
                g_screen.GetOrthographicDrawContext()->EndDraw();
            }
        }
    } else {
        g_screen.GetOrthographicDrawContext()->BeginDraw(false);
        if (!g_GameFlow.levelIsShell && !IsPaused(g_PauseScreen)) {
            if (g_inputMgr.IsReady(0)) {
                g_scene.GetPlayer(0)->hud.Draw(dt);
                if (!g_GameFlow.levelIsShell && !g_GameSettings.GetCurrentSavePointID())
                    UpdateXFilesText(dt);
            }
        } else {
            DrawLetterbox(0, dt);
        }
        g_pPopUpMessageHandler->PopUpMessageHandler_Loop(dt);
        g_screen.GetOrthographicDrawContext()->EndDraw();
    }

    if (g_bInMultiplayerMode)
        g_viewport = g_mpViewports[6];
    else if (g_bCoopMultiplayer)
        g_viewport = g_mpViewports[2];
    g_screen.GetOrthographicDrawContext()->SetViewport(g_viewport);
    g_screen.GetOrthographicDrawContext()->BeginDraw(false);
    if (g_bCoopMultiplayer)
        UpdateXFilesText(dt);
    CFader::Update(dt);
    if (g_GameFlow.levelIsShell || g_GameFlow.levelEnding)
        g_Shell.Draw();
    else
        g_PauseScreen.Draw();
    g_screen.GetOrthographicDrawContext()->EndDraw();

    g_pDrawContext->BeginDraw(false);
    static CMatrix ident(1);
    g_pDrawContext->modelView = &ident;
    if (g_bInMultiplayerMode && g_bMPEndLevel) {
        g_viewport.SetRect(0.0f, 0.0f, 1.0f, 1.0f);
        if (!(g_MPShowScoreTimer <= 0.0f)) {
            g_MPShowScoreTimer -= dt;
        } else if (g_bBeginMPEndGameFadeOut) {
            CFader::FadeOut(CFader::BLACK, 60.0f);
            g_bBeginMPEndGameFadeOut = 0;
        }
        if (!CFader::IsFading() && !g_bBeginMPEndGameFadeOut) {
            SetWon(g_GameSettings, true);
            g_GameFlow.levelEnding = 1;
        }
    }
    g_pDrawContext->EndDraw();
    EAGL::TevStage::SetPS2StyleOverBright(false, false);
}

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
                    g_scene.GetPlayer(i)->hud.minutesRemaining = time;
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

void WaitScreen() {
    g_bGameLoopDrawNeedsWait = 0;
    g_LoopState = 3;
    g_screen.Flip();
    float tick = CScreen::m_sTickValue;
    g_frameDel = tick * g_screen.Wait();
}

void ClearTimer() {
    g_frameDel = 1.0f;
    CScreen::ResetTimer();
}
