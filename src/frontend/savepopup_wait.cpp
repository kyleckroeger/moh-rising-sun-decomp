// AI-assisted GR8E69 reconstruction; see docs/research/save-popups.md.
#include "profile.h"
#include "SaveGamePopups.h"
#include "Camera.h"
#include "Screen.h"
#include "DrawContext.h"
#include "SoundManager.h"
#include <list>
// Method-only views of original global storage; no allocation or complete layout is implied.
class CViewport { public: void SetRect(float, float, float, float); };
class CScreenEAGL { public: CDrawContext *GetOrthographicDrawContext() const; };
extern CViewport g_viewport;
extern CScreenEAGL g_screen;
extern _STL::list<CSaveGamePopup *> g_listPopups;
extern int g_bBackgroundEnabled, g_bDisableSound;
extern float g_frameDel;
void Gameloop_Draw(float); void SoundSync(); void WaitScreen();
namespace GBALink { void Update(); }
extern "C" { void SNDSYS_entercritical(); void SNDSYS_leavecritical(); float SNDPROFILE_iopcpu(); void SYNCTASK_run(int); }
// Inferred inline helpers.
static inline void UpdateFrustum(CCamera &camera, CScreen &screen, CViewport &viewport) {
    camera.frustum.Set(camera, screen, viewport);
    camera.frustum.Transform(camera.localToWorld);
}
static inline void UpdateSound(cSoundMan &sound, float delta) {
    if (!g_bDisableSound) {
        SNDSYS_entercritical();
        sound.ServiceStreams();
        sound.schedule.Update(delta);
        SNDSYS_leavecritical();
        if (sound.field_86f8 % 20 == 0) sound.field_86f4 = SNDPROFILE_iopcpu();
        ++sound.field_86f8;
    }
}
void CSaveGamePopup::Wait() {
    if (g_bBackgroundEnabled) Gameloop_Draw(g_frameDel);
    g_inputMgr.Update(g_frameDel);
    if (g_listPopups.front()) g_listPopups.front()->Update(g_frameDel);
    g_viewport.SetRect(0.0f, 0.0f, (float)CScreen::m_sWidth, (float)CScreen::m_sHeight);
    UpdateFrustum(g_camera, (CScreen &)g_screen, g_viewport);
    g_screen.GetOrthographicDrawContext()->Begin(0);
    _STL::list<CSaveGamePopup *>::reverse_iterator i = g_listPopups.rbegin(), end = g_listPopups.rend();
    for (; i != end; ++i) (*i)->Draw();
    if (g_GameFlow.levelIsShell) { g_Shell.UpdateUnplugged(); g_Shell.DrawUnplugged(); }
    else { g_PauseScreen.UpdateUnplugged(); g_PauseScreen.DrawUnplugged(); }
    g_screen.GetOrthographicDrawContext()->End();
    UpdateSound(g_SoundMan, 1.0f);
    SYNCTASK_run(0); SoundSync(); GBALink::Update(); WaitScreen();
}
