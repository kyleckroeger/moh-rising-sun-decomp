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
#include "Objectives.h"
#include "GameSettingsViews.h"
#include "Screen.h"
#include "Camera.h"

void BSUtilInitScriptingSystem(bool);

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

class BSObject;
class TriggerObject;
int BSSendMessage(unsigned short, BSObject *, TriggerObject *, BSObject *, void *);
void RestartPlayer(CPlayerObject *, bool, unsigned char);
void FindPlayerStartTriggerAndCreatePlayer(int, unsigned int);

class CViewport {
  public:
    void SetRect(float, float, float, float);
    unsigned char unknown00[0x18];
    int view;
    void SetView(int index) { view = index; }
    unsigned char unknown1c[0x70 - 0x1c];
};

// Standalone view bounded by the allocation in Phase07.
class CPlayerObject {
  public:
    void *operator new(unsigned int);
    CPlayerObject();
    void Init();
    void InitMultiplayer(SMPPlayerData *, bool);
    unsigned char unknown00[0x10d8];
    int viewWord;
    int playerIndex;
    unsigned char unknown10e0[0x1150 - 0x10e0];
    unsigned char camera[0x2c0]; // +0x1150, through the start of the HUD.
    unsigned char unknown1410[0x1c50 - 0x1410];
    CPlayerObject *field_1c50;
    unsigned char unknown1c54[0x1f20 - 0x1c54];
};

extern CViewport g_mpViewports[7];
extern unsigned char g_iActiveViewPort;
extern CPlayerObject *g_pPlayers[4];
extern const float DEFAULT_FOV;

static inline void SetupClip(CCamera &camera) {
    camera.nearClip = 0.4f;
    camera.farClip = 200.0f;
    camera.cameraToClipValid = 0;
    camera.worldToClipValid = 0;
    camera.field_160 = 1;
}

typedef char PlayerSizeCheck[sizeof(CPlayerObject) == 0x1f20 ? 1 : -1];
typedef char ViewportSizeCheck[sizeof(CViewport) == 0x70 ? 1 : -1];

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
            g_pPlayers[i]->field_1c50 = g_pPlayers[i];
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
        g_pPlayers[0]->field_1c50 = g_pPlayers[0];
        FindPlayerStartTriggerAndCreatePlayer(0, g_GameSettings.GetCurrentSavePointID());
    }
    for (int i = 0; i < g_NumPlayers; ++i) {
        CCamera &camera = *(CCamera *)g_pPlayers[i]->camera;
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
