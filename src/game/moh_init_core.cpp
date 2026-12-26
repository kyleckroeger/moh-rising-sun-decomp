// AI-assisted reconstruction from GR8E69 Moh3.cpp. See docs/GameLoop.md.
#include "GameSettingsViews.h"
#include "SceneNode.h"
#include "LevelAllocationScope.h"
#include "MohCore.h"
#include "Color.h"

namespace GlobalColorModifier { void Init(); }
namespace EALA { namespace Character { class Animation { public: static void Init(); }; } }
extern CCamera g_camera;
extern KEYMAP g_keymap[];
extern CScreen *g_pScreen;
extern CStaticScreen g_StaticScreen;
extern int g_bBotsActive;
extern int g_levelWeaponSetID;
extern "C" unsigned int OSGetTick();
extern "C" void SYNCTASK_run(int);
extern "C" void THREAD_yieldticks(int);
void SoundDisable(bool);
void InitREAL();
void MathLLAngleInit();
void MathFunSRandom(unsigned int);
void NightRunnerInit();
void TLT_Async_StartSystem();
int TLT_Async_LoadSystem();
void SoundInit(ESoundMode);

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
