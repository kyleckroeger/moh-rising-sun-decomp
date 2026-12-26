// SaveGameCore.cpp: the screens run from inside the save and load flow: their stack, the loop that waits on one, drawing
// and text. See docs/research/save-popups.md and docs/research/frontend-popup-list.md.
#pragma implementation "SaveGamePopup.h"
#include "FEString.h"
#include "FESimpleImage.h"
#include "profile.h"
#include <map>
#include "FEImage.h"
#include "GameObjects.h"
#include "SaveGamePopup.h"
#include "FEngine.h"
#include "FengInterface.h"
#include "Shell.h"
#include "ShellManager.h"
#include "GameSettings.h"
#include "LoopScreen.h"
#include "Viewport.h"
#include <math.h>
#include <list>
#include "Camera.h"
#include "DrawContext.h"
#include "SoundManager.h"

static unsigned int g_uInstanceCount = 0;
static char *g_pAssets = 0;
static int g_bBackgroundEnabled = 0;
static _STL::list<CSaveGamePopup *> g_listPopups; // The front one is active.

void CSaveGamePopup::EnableBackground() { g_bBackgroundEnabled = 1; }
void CSaveGamePopup::DisableBackground() { g_bBackgroundEnabled = 0; }
int CSaveGamePopup::IsBackgroundEnabled() { return g_bBackgroundEnabled; }

char *TLT_LoadFileNormal(const char *, int *, int);
void TLT_ForceLoadFileNormalLocked(bool);
CSaveGamePopup::CSaveGamePopup(const char *name) {
    static const char *filename = "data\\SaveGame\\SaveGame.viv";
    displayed = 1;
    if (g_uInstanceCount == 0) g_pAssets = TLT_LoadFileNormal(filename, 0, 0);
    engine = new ("source/SaveGame/SaveGameCore.cpp:103") FEngine;
    interface = new ("source/SaveGame/SaveGameCore.cpp:106") CFengInterface(engine);
    engine->game = interface;
    engine->SetExecution(true);
    engine->SetNumJoyPads(4);
    interface->SetBigFilePtr(g_pAssets);
    interface->RegisterUIObject(this);
    package = engine->PushPackage(name, 0, 255);
    TLT_ForceLoadFileNormalLocked(true);
    sprite = new ("source/SaveGame/SaveGameCore.cpp:129") CSprite("data\\loading\\medal.gsh", (CSprite::ESpriteLoadType)2);
    unknown_14 = 0;
    TLT_ForceLoadFileNormalLocked(false);
    ++g_uInstanceCount;
}
CSaveGamePopup::~CSaveGamePopup() {
    engine->UnloadPackage(package);
    delete interface;
    delete engine;
    if (--g_uInstanceCount == 0) {
        MEM_free(g_pAssets);
        g_pAssets = 0;
    }
    if (sprite) { delete sprite; sprite = 0; }
}

void CSaveGamePopup::Update(float delta) {
    if (!g_GameFlow.unknown_0 && !g_GameFlow.levelEnding) g_inputMgr.CheckControllers(true);
    engine->Update((long)(delta * 20.0f));
}

// DrawPoly's original type tag and observed 24-byte vertex layout. Fields are descriptive.
struct _spritepolyvert {
    float s, t, x, y, z;
    unsigned char r, g, b, a;
};
// Corner positions of the turning icon, centered on cx and 110 lines down.
#define ICON_LEFT(cx) (cx) * CScreen::m_sWidthScale - halfWidth
#define ICON_RIGHT(cx) (cx) * CScreen::m_sWidthScale + halfWidth
#define ICON_TOP CScreen::m_sHeightScale * 110.0f - halfHeight
#define ICON_BOTTOM CScreen::m_sHeightScale * 110.0f + halfHeight
void CSaveGamePopup::Draw() {
    if (!displayed) return;
    engine->Render();
    if (!sprite) return;
    float frame = (float)unknown_14++;
    if (unknown_14 > 32) unknown_14 = 0;
    // Preserve the double scale and the original rounding before the trig calls.
    float angle = frame * 0.19039955476301776;
    float widthScale = CScreen::m_sWidthScale;
    float &height = CScreen::m_sHeightScale;
    float halfWidth = widthScale * (cosf(angle) * 16.0f);
    sinf(angle);
    float halfHeight = height * 16.0f;
    float center = CScreen::m_sVideoMode == 0 ? 95.0f : 75.0f;
    _spritepolyvert left[4] = {
        {0.0f, 0.0f, ICON_LEFT(center), ICON_TOP, 1.0f, 128, 128, 128, 255},
        {1.0f, 0.0f, ICON_RIGHT(center), ICON_TOP, 1.0f, 128, 128, 128, 255},
        {1.0f, 1.0f, ICON_RIGHT(center), ICON_BOTTOM, 1.0f, 128, 128, 128, 255},
        {0.0f, 1.0f, ICON_LEFT(center), ICON_BOTTOM, 1.0f, 128, 128, 128, 255},
    };
    _spritepolyvert right[4] = {
        {0.0f, 0.0f, ICON_LEFT(640.0f - center - 5.0f), ICON_TOP, 1.0f, 128, 128, 128, 255},
        {1.0f, 0.0f, ICON_RIGHT(640.0f - center - 5.0f), ICON_TOP, 1.0f, 128, 128, 128, 255},
        {1.0f, 1.0f, ICON_RIGHT(640.0f - center - 5.0f), ICON_BOTTOM, 1.0f, 128, 128, 128, 255},
        {0.0f, 1.0f, ICON_LEFT(640.0f - center - 5.0f), ICON_BOTTOM, 1.0f, 128, 128, 128, 255},
    };
    sprite->DrawPoly(left, 4, CSprite::Polygon);
    sprite->DrawPoly(right, 4, CSprite::Polygon);
}

void CSaveGamePopup::ProcessUIEvent(unsigned int event, unsigned int, FEObject *object, FEPackage *) {
    OnUIEvent(event, object);
}
void CSaveGamePopup::ProcessSoundEvent(unsigned int event, unsigned int, FEObject *object, FEPackage *) {
    OnSoundEvent(event, object);
}

void CSaveGamePopup::Push() { g_listPopups.push_front(this); unknown_14 = 0; OnPush(); }
void CSaveGamePopup::Pop() { g_listPopups.pop_front(); }

extern int g_bDisableSound;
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
    g_screen.GetOrthographicDrawContext()->BeginDraw(false);
    _STL::list<CSaveGamePopup *>::reverse_iterator i = g_listPopups.rbegin(), end = g_listPopups.rend();
    for (; i != end; ++i) (*i)->Draw();
    if (g_GameFlow.levelIsShell) { g_Shell.UpdateUnplugged(); g_Shell.DrawUnplugged(); }
    else { g_PauseScreen.UpdateUnplugged(); g_PauseScreen.DrawUnplugged(); }
    g_screen.GetOrthographicDrawContext()->EndDraw();
    UpdateSound(g_SoundMan, 1.0f);
    SYNCTASK_run(0); SoundSync(); GBALink::Update(); WaitScreen();
}

extern "C" { unsigned int USTR_length(const wchar_t *); void USTR_copy(wchar_t *, const wchar_t *); }
// Inferred inline helper.
static inline void SetText(FEString *string, const wchar_t *text) {
    string->text = (const short *)text;
}
void CSaveGamePopup::SetString(FEString *string, const wchar_t *text, bool wrap) {
    wchar_t buffer[1024];
    buffer[0] = 0;
    unsigned int length = 0;
    if (text) { length = USTR_length(text); USTR_copy(buffer, text); }
    if (wrap) {
        unsigned int i = 0, lastBreak = 0, lastSpace = 0;
        for (; i < length; ++i) {
            if (i - lastBreak > 37 && lastSpace) {
                buffer[lastSpace] = '\n';
                lastBreak = lastSpace;
            }
            if (buffer[i] == ' ') lastSpace = i;
        }
    }
    // Nonbreaking spaces become ordinary spaces only after wrapping.
    for (unsigned int i = 0; i < length; ++i)
        if (buffer[i] == 0xa0) buffer[i] = ' ';
    SetText(string, buffer);
    string->flags |= 0x400000;
}
