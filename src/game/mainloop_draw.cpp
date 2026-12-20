// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#include "LevelPlayer.h"
#include "HeadsUpDisplay.h"
#include "GameSettings.h"
#include "Shell.h"
#include "ShellManager.h"
#include "PauseMenu.h"
#include "Camera.h"
#include "LoopViewport.h"
#include "LoopScreen.h"
#include "DrawContext.h"
#include "Fog.h"
#include "EAGLMaterial.h"
#include "TevStage.h"
#include "Color.h"

extern int g_bGameLoopDrawNeedsWait;
extern int g_bInMultiplayerMode;
extern int g_bCoopMultiplayer;
extern int g_bCoopFullscreen;
extern int g_bMPEndLevel;
extern int g_bBeginMPEndGameFadeOut;
extern float g_MPShowScoreTimer;
extern int g_NumPlayers;
extern unsigned char g_iActiveViewPort;
extern CDrawContext *g_pDrawContext;
class PopUpMessageHandler { public: void PopUpMessageHandler_Loop(float); };
extern PopUpMessageHandler *g_pPopUpMessageHandler;

class CFader {
  public:
    static void Update(float);
    static bool IsFading();
    static void FadeOut(CColor, float);
    static CColor BLACK;
};
void WaitScreen();
void UpdateXFilesText(float);

// Shared local matrix and initialization guard in this copy of mainloop.cpp.
extern CMatrix identity __asm__("ident.11100");
extern int identityReady __asm__("_.tmp_0.11101");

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
    g_pDrawContext->Begin(1);
    g_scene.Draw(*g_pDrawContext, g_fog);
}

inline void CFog::Enable(bool enable) {
    EAGL::Device::Get()->GetCurrentRenderContext()->extensionData.SetFogEnable(enable);
}

static inline void DrawLetterbox(int i, float dt) {
    if (g_scene.GetPlayer(i)->letterbox && g_inputMgr.IsReady(i))
        g_scene.GetPlayer(i)->Hud().Draw(dt);
}

static inline void InitializeIdentity(CMatrix &matrix) {
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    matrix.GetSlot(0);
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
            CCamera &camera = *(CCamera *)player->camera;
            if (IsPaused(g_PauseScreen)) {
                float fov = player->fov * 0.0174532942f;
                camera.SetPerspective(fov, fov * CCamera::ASPECT_4x3);
            }
            BeginScene(camera);
            g_pDrawContext->End();
        } else {
            for (int i = 0; i < g_NumPlayers; ++i) {
                SetView(i);
                CPlayerObject *player = g_scene.GetPlayer(i);
                BeginScene(*(CCamera *)player->camera);
                g_pDrawContext->End();
            }
        }
    } else {
        CPlayerObject *player = g_scene.GetPlayer(0);
        BeginScene(*(CCamera *)player->camera);
    }
    if (!g_bInMultiplayerMode && !g_bCoopMultiplayer)
        g_pDrawContext->End();
    g_fog.Enable(false);

    if (g_bInMultiplayerMode || g_bCoopMultiplayer) {
        if (g_bCoopFullscreen) {
            if (g_bCoopMultiplayer)
                g_viewport = g_mpViewports[2];
            else
                g_viewport = g_mpViewports[6];
            g_screen.GetOrthographicDrawContext()->SetViewport(g_viewport);
            g_screen.GetOrthographicDrawContext()->Begin(0);
            DrawLetterbox(0, dt);
            g_screen.GetOrthographicDrawContext()->End();
        } else {
            for (int i = 0; i < g_NumPlayers; ++i) {
                SetView(i);
                g_screen.GetOrthographicDrawContext()->SetViewport(g_mpViewports[6]);
                g_screen.GetOrthographicDrawContext()->Begin(0);
                CViewport saved;
                saved = g_viewport;
                if (!g_GameFlow.levelIsShell && !IsPaused(g_PauseScreen)) {
                    if (g_inputMgr.IsReady(i)) {
                        g_scene.GetPlayer(i)->Hud().Draw(dt);
                        if (g_NumPlayers == 3 && i == 2) {
                            g_viewport = g_mpViewports[g_iActiveViewPort + 2];
                            g_scene.GetPlayer(0)->Hud().DrawFragCount(true, false);
                        }
                    }
                } else {
                    DrawLetterbox(i, dt);
                }
                g_viewport = saved;
                g_pPopUpMessageHandler->PopUpMessageHandler_Loop(dt);
                g_screen.GetOrthographicDrawContext()->End();
            }
        }
    } else {
        g_screen.GetOrthographicDrawContext()->Begin(0);
        if (!g_GameFlow.levelIsShell && !IsPaused(g_PauseScreen)) {
            if (g_inputMgr.IsReady(0)) {
                g_scene.GetPlayer(0)->Hud().Draw(dt);
                if (!g_GameFlow.levelIsShell && !g_GameSettings.GetCurrentSavePointID())
                    UpdateXFilesText(dt);
            }
        } else {
            DrawLetterbox(0, dt);
        }
        g_pPopUpMessageHandler->PopUpMessageHandler_Loop(dt);
        g_screen.GetOrthographicDrawContext()->End();
    }

    if (g_bInMultiplayerMode)
        g_viewport = g_mpViewports[6];
    else if (g_bCoopMultiplayer)
        g_viewport = g_mpViewports[2];
    g_screen.GetOrthographicDrawContext()->SetViewport(g_viewport);
    g_screen.GetOrthographicDrawContext()->Begin(0);
    if (g_bCoopMultiplayer)
        UpdateXFilesText(dt);
    CFader::Update(dt);
    if (g_GameFlow.levelIsShell || g_GameFlow.levelEnding)
        g_Shell.Draw();
    else
        g_PauseScreen.Draw();
    g_screen.GetOrthographicDrawContext()->End();

    g_pDrawContext->Begin(0);
    if (!identityReady) {
        InitializeIdentity(identity);
        identityReady = 1;
    }
    g_pDrawContext->modelView = &identity;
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
    g_pDrawContext->End();
    EAGL::TevStage::SetPS2StyleOverBright(false, false);
}
