// The display's lifetime and its main Draw, from HeadsUpDisplay.cpp. AI-assisted GR8E69 reconstruction.
// Frontline UserInterface.cpp by kyleckroeger and contributors (CC0) informed the control flow.
// See docs/research/hud-drawing.md.
#include "HudDrawing.h"
#include "Toilet.h"
#include "GameSettings.h"
#include "HudPlayer.h"
#include <string.h>
#include "Font.h"

class CInputManager {
public:
    int GetValue(unsigned char, unsigned short) const;
};

extern CInputManager g_inputMgr;
extern int g_bMPEndLevel;
extern _spritepolyvert LetterBoxVerts[8];

extern "C" void *DWI_alloc(const char *, int, int);
inline void *operator new(unsigned int size, const char *label) { return DWI_alloc(label, size, 1024); }

extern CFont *timestampFont;
extern int bReady;
extern CSprite *g_pAlliedIcon, *g_pJapaneseIcon, *g_pSmallAlliedIcon, *g_pSmallJapaneseIcon;
void InitTimeStampStuff();
void ResetTimeStampStuff();

// Inferred accessors: the original emits these strings before the constructor's constants.
static inline const char *DialPath() { return "data\\compassDial.gsh"; }
static inline const char *EdgePath() { return "data\\compassEdge.gsh"; }
static inline const char *HealthPath() { return "data\\healthMeter.gsh"; }
static inline const char *HitPath() { return "data\\hitMeter.gsh"; }
static inline const char *BlackPath() { return "data\\blackSprite.gsh"; }

CHeadsUpDisplay::CHeadsUpDisplay() {
    ++bulletTextCount;
    unknown7c4 = 100.0f;
    rect10.Set(0.0f, 1.0f, 0.0f);
    unknown7c8 = 1.0f;
    unknown7cc = 0.0f;
    unknown7d0 = 1.0f;
    compassState = InterfaceStateUnknown;
    ammoState = InterfaceStateUnknown;
    compassTime = 4.5f;
    unknown7ac &= 0x0fffffff;
    ammoTime = 4.5f;
    unknown7d4 = 1.0f;
    unknown7ec = 4.5f;
    unknown80c = 0.0f;
    unknown804 = 4.5f;
    lastReserveAmmo = 0;
    lastClipAmmo = 0;
    lastGrenades = 0;
    lastWeapon = 0;
    unknown83c = 0;
    unknown808 = 1;
    player = 0;
    lastHealth = 0.0f;
    bulletText = 0;
}

// The destructor and Shutdown release the display's shared sprites and fonts.
CHeadsUpDisplay::~CHeadsUpDisplay() {
    if (!g_bInMultiplayerMode) {
        delete healthSprite;
        delete compassSprite;
        delete hitMeterSprite;
        delete compassEdgeSprite;
        delete blackSprite;
        bulletTextCount--;
        if (bulletTextCount == 0) {
            delete bulletText;
            bulletText = 0;
        }
    }
}

void CHeadsUpDisplay::Shutdown() {
    bReady = 0;
    if (circleSprite) {
        delete circleSprite;
        circleSprite = 0;
    }
    if (g_pAlliedIcon) {
        delete g_pAlliedIcon;
        g_pAlliedIcon = 0;
    }
    if (g_pJapaneseIcon) {
        delete g_pJapaneseIcon;
        g_pJapaneseIcon = 0;
    }
    if (g_pSmallAlliedIcon) {
        delete g_pSmallAlliedIcon;
        g_pSmallAlliedIcon = 0;
    }
    if (g_pSmallJapaneseIcon) {
        delete g_pSmallJapaneseIcon;
        g_pSmallJapaneseIcon = 0;
    }
    if (compassSprite) {
        delete compassSprite;
        compassSprite = 0;
    }
    if (compassEdgeSprite) {
        delete compassEdgeSprite;
        compassEdgeSprite = 0;
    }
    if (healthSprite) {
        delete healthSprite;
        healthSprite = 0;
    }
    if (hitMeterSprite) {
        delete hitMeterSprite;
        hitMeterSprite = 0;
    }
    if (dotSprite) {
        delete dotSprite;
        dotSprite = 0;
    }
    if (greySprite) {
        delete greySprite;
        greySprite = 0;
    }
    if (starSprite) {
        delete starSprite;
        starSprite = 0;
    }
    if (blackSprite) {
        delete blackSprite;
        blackSprite = 0;
    }
    if (timestampFont) {
        delete timestampFont;
        timestampFont = 0;
    }
    ResetTimeStampStuff();
}

void CHeadsUpDisplay::Init() {
    compassScale = 1.0f;
    timerScale = ammoScale = 1.0f;
    if (g_bInMultiplayerMode) {
        if (!circleSprite)
            circleSprite = new ("source/UserInterface/HeadsUpDisplay.cpp:545") CSprite("data\\blackCircle.gsh", CSprite::SpriteLoadUnknown1);
        if (!bReady) {
            bReady = 1;
            g_pAlliedIcon = new ("source/UserInterface/HeadsUpDisplay.cpp:553") CSprite("data\\IconAllied.gsh", CSprite::SpriteLoadUnknown1);
            g_pJapaneseIcon = new ("source/UserInterface/HeadsUpDisplay.cpp:554") CSprite("data\\IconJap.gsh", CSprite::SpriteLoadUnknown1);
            g_pAlliedIcon->scaleVertical = 0;
            g_pAlliedIcon->scaleHorizontal = 0;
            g_pJapaneseIcon->scaleVertical = 0;
            g_pJapaneseIcon->scaleHorizontal = 0;
            g_pSmallAlliedIcon = new ("source/UserInterface/HeadsUpDisplay.cpp:558") CSprite("data\\smallAlliedFlag.gsh", CSprite::SpriteLoadUnknown1);
            g_pSmallJapaneseIcon = new ("source/UserInterface/HeadsUpDisplay.cpp:559") CSprite("data\\smallAxisFlag.gsh", CSprite::SpriteLoadUnknown1);
        }
        if (g_NumPlayers > 2) {
            compassScale = 0.56f;
            timerScale = ammoScale = 0.65f;
        } else if (g_NumPlayers == 2) {
            compassScale = 0.8f;
            timerScale = ammoScale = 0.9f;
        }
    }
    const char *dial = DialPath();
    LevelFileContentsStruct_ *level = TLT_FindNextResourceByType((TLTResourceID)27, 0);
    if (level)
        dial = (const char *)level->data[99]->value;
    if (!compassSprite) {
        if (dial)
            compassSprite = new ("source/UserInterface/HeadsUpDisplay.cpp:590") CSprite(dial, CSprite::SpriteLoadUnknown1);
        if (!compassSprite)
            compassSprite = new ("source/UserInterface/HeadsUpDisplay.cpp:593") CSprite(DialPath(), CSprite::SpriteLoadUnknown1);
    }
    if (!compassEdgeSprite)
        compassEdgeSprite = new ("source/UserInterface/HeadsUpDisplay.cpp:596") CSprite(EdgePath(), CSprite::SpriteLoadUnknown1);
    if (!healthSprite)
        healthSprite = new ("source/UserInterface/HeadsUpDisplay.cpp:602") CSprite(HealthPath(), CSprite::SpriteLoadUnknown1);
    if (!hitMeterSprite)
        hitMeterSprite = new ("source/UserInterface/HeadsUpDisplay.cpp:605") CSprite(HitPath(), CSprite::SpriteLoadUnknown1);
    if (g_bInMultiplayerMode) {
        if (!dotSprite)
            dotSprite = new ("source/UserInterface/HeadsUpDisplay.cpp:633") CSprite("data\\dot.gsh", CSprite::SpriteLoadUnknown1);
        if (!greySprite)
            greySprite = new ("source/UserInterface/HeadsUpDisplay.cpp:636") CSprite("data\\grey.gsh", CSprite::SpriteLoadUnknown1);
        if (!starSprite)
            starSprite = new ("source/UserInterface/HeadsUpDisplay.cpp:639") CSprite("data\\star.gsh", CSprite::SpriteLoadUnknown1);
    }
    if (!blackSprite)
        blackSprite = new ("source/UserInterface/HeadsUpDisplay.cpp:654") CSprite(BlackPath(), CSprite::SpriteLoadUnknown1);
    if (!timestampFont)
        InitTimeStampStuff();
    LevelFileContentsStruct_ *fonts = TLT_FindNextResourceByType((TLTResourceID)25, 0);
    char *file = (char *)TLT_LoadFileFromLevelBigFile((const char *)fonts->data[1]->value, 0);
    if (!bulletText) {
        bulletText = new ("source/UserInterface/HeadsUpDisplay.cpp:678") CFont(file);
        bulletText->SetColor(CColor(64, 64, 64, 64));
        bulletText->SetScale(CScreen::m_sWidthScale, CScreen::m_sHeightScale);
    }
    if (CScreen::m_spScreen)
        bulletText->SetDepth(CScreen::m_spScreen->GetDepthBufferMax());
    SetCompassState(InterfaceStateUnknown);
    SetAmmoState(InterfaceStateUnknown);
    letterboxState = 0;
    hitStatus[0] = 0.0f;
    hitStatus[1] = 0.0f;
    hitStatus[2] = 0.0f;
    hitStatus[3] = 0.0f;
    compassAngle = 0.0f;
    compassVelocity = 0.0f;

    LevelFileContentsStruct_ *settings = TLT_FindNextResourceByType((TLTResourceID)27, 0);
    if (settings && settings->data[48]->value)
        unknown83c = 1;
    int profile = 0;
    if (g_bCoopMultiplayer && player)
        profile = g_GameSettings.GetProfileIndexFromPlayerID(player->GetPlayerIndex());
    if (settings && settings->data[49]->value &&
        (g_bInMultiplayerMode || !g_GameSettings.profile->profiles[profile].hudOption)) {
        unknown808 = 0;
        compassTime = 0.0f;
        ammoTime = 0.0f;
        unknown7ec = 0.0f;
    }
    if (!g_bInMultiplayerMode)
        unknown808 = g_GameSettings.profile->profiles[profile].hudOption;
    ResetTimeStampStuff();
}

void CHeadsUpDisplay::Reset() {
    letterboxState = 0;
}

// Draw's last constant, kept apart: DrawFragCount's strings follow it without alignment padding.
static const float letterboxHeight[] __attribute__((section(".rodata.letterbox"), aligned(4))) = {83.0f};

static inline int CrosshairEnabled(IMovingSceneNode *player) {
    SPlayerProfile *profile = &g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[player->GetPlayerIndex()]];
    return profile->unknown_29;
}

void CHeadsUpDisplay::Draw(float elapsed) {
    static int firstframe = 1;
    Update(elapsed);
    if (g_GameSettings.CurrentLevelIsShell() || g_GameFlow.levelEnding)
        return;
    if (!firstframe) {
        if (!letterboxState) {
            if (!(((CPlayerObject *)player)->flags & 0x40000000)) {
                if (g_bInMultiplayerMode || g_bCoopMultiplayer) {
                    if (!g_bMPEndLevel) {
                        CPlayerWeaponObject *weapon = ((CPlayerObject *)player)->GetCurrentPlayerWeapon();
                        int ammo = -1;
                        int aiming = (((CPlayerObject *)player)->pathFlags >> 27) & 1;
                        int reloading = 0;
                        if (weapon) {
                            CWeapon *gun = weapon->weapon;
                            if (gun->properties->weaponType == 4)
                                ammo = gun->reserveAmmo + gun->loadedAmmo;
                            if (ammo != 0)
                                reloading = gun->reloading;
                            if (!weapon->aimOverlay)
                                aiming = 0;
                        } else {
                            aiming = 0;
                        }
                        if (g_bInMultiplayerMode)
                            DrawTargetName(elapsed);
                        if ((!(((CPlayerObject *)player)->pathFlags & 0x4000) && !aiming) || reloading) {
                            DrawBulletStats();
                            DrawCompass();
                            DrawHitStatus();
                            if (weapon && (weapon->flags & 0x40000000))
                                DrawWeaponName(weapon->weaponName);
                        }
                        if (g_bInMultiplayerMode)
                            DrawTimeRemaining();
                        if (weapon && ((((CPlayerObject *)player)->pathFlags & 0x08000000) || CrosshairEnabled(player)) &&
                            (!weapon->weapon->reloading || !ammo)) {
                            if (weapon->aimOverlay && (((CPlayerObject *)player)->pathFlags & 0x08000000)) {
                                float left = g_viewport.left;
                                float top = g_viewport.top;
                                float right = g_viewport.left + g_viewport.width;
                                float bottom = g_viewport.top + g_viewport.height;
                                _spritepolyvert v[4] = {
                                    {0.0f, 0.0f, left, top, 0.0f, {128, 128, 128, 255}},
                                    {1.0f, 0.0f, right, top, 0.0f, {128, 128, 128, 255}},
                                    {1.0f, 1.0f, right, bottom, 0.0f, {128, 128, 128, 255}},
                                    {0.0f, 1.0f, left, bottom, 0.0f, {128, 128, 128, 255}},
                                };
                                if (g_NumPlayers == 2) {
                                    v[0].v = v[1].v = 0.2f;
                                    v[2].v = v[3].v = 0.8f;
                                } else if (g_NumPlayers > 2) {
                                    v[0].u = v[3].u = 0.2f;
                                    v[1].u = v[2].u = 0.8f;
                                    v[0].v = v[1].v = 0.2f;
                                    v[2].v = v[3].v = 0.8f;
                                }
                                weapon->aimOverlay->DrawPoly(v, 4, CSprite::Polygon);
                            } else if (weapon->crosshair) {
                                float scale = 1.0f;
                                if (g_bInMultiplayerMode && g_NumPlayers > 2)
                                    scale = 0.5f;
                                CSprite *cursor = weapon->crosshair;
                                float x = g_viewport.left + g_viewport.width * 0.5f;
                                float y = g_viewport.top;
                                y += g_viewport.height * 0.5f;
                                float width = cursor->width * scale;
                                float height = cursor->height * scale;
                                DrawSprite(x, y, width, height, *cursor, CColor(160, 160, 160, 255), true, 0.0f);
                            }
                        }
                        if ((!(((CPlayerObject *)player)->pathFlags & 0x4000) && !aiming) || reloading)
                            DrawRadar();
                        if (g_bInMultiplayerMode &&
                            ((((CPlayerObject *)player)->flags & 0x20000000) ||
                             g_inputMgr.GetValue(player->GetPlayerIndex(), 21)))
                            DrawFragCount(false, false);
                    }
                    DrawViewportEdge();
                } else {
                    CPlayerWeaponObject *weapon = ((CPlayerObject *)player)->GetCurrentPlayerWeapon();
                    int ammo = -1;
                    int aiming = (((CPlayerObject *)player)->pathFlags >> 27) & 1;
                    int reloading = 0;
                    if (weapon) {
                        CWeapon *gun = weapon->weapon;
                        if (gun->properties->weaponType == 4)
                            ammo = gun->reserveAmmo + gun->loadedAmmo;
                        if (ammo != 0)
                            reloading = gun->reloading;
                        if (!weapon->aimOverlay)
                            aiming = 0;
                    } else {
                        aiming = 0;
                    }
                    if ((!(((CPlayerObject *)player)->pathFlags & 0x4000) && !aiming) || reloading) {
                        DrawBulletStats();
                        DrawCompass();
                        DrawHitStatus();
                        if (weapon && (weapon->flags & 0x40000000))
                            DrawWeaponName(weapon->weaponName);
                    }
                    if (weapon && ((((CPlayerObject *)player)->pathFlags & 0x08000000) || CrosshairEnabled(player)) &&
                            (!weapon->weapon->reloading || !ammo)) {
                        if (weapon->aimOverlay && (((CPlayerObject *)player)->pathFlags & 0x08000000)) {
                            float right = CScreen::m_sWidth;
                            float bottom = CScreen::m_sHeight;
                            _spritepolyvert v[4] = {
                                {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, {128, 128, 128, 255}},
                                {1.0f, 0.0f, right, 0.0f, 0.0f, {128, 128, 128, 255}},
                                {1.0f, 1.0f, right, bottom, 0.0f, {128, 128, 128, 255}},
                                {0.0f, 1.0f, 0.0f, bottom, 0.0f, {128, 128, 128, 255}},
                            };
                            weapon->aimOverlay->DrawPoly(v, 4, CSprite::Polygon);
                        } else if (weapon->crosshair) {
                            CSprite *cursor = weapon->crosshair;
                            float x = (int)CScreen::m_sWidth * 0.5f - cursor->width * 0.5f;
                            float y = CScreen::m_sHeight * 0.5f - cursor->height * 0.5f;
                            cursor->Draw(x, y, CColor(128, 128, 128, 255));
                        }
                    }
                }
            } else if (((CPlayerObject *)player)->pathFlags & 0x01000000) {
                float right = CScreen::m_sWidth;
                float bottom = CScreen::m_sHeight;
                _spritepolyvert v[4] = {
                    {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, {128, 128, 128, 255}},
                    {1.0f, 0.0f, right, 0.0f, 0.0f, {128, 128, 128, 255}},
                    {1.0f, 1.0f, right, bottom, 0.0f, {128, 128, 128, 255}},
                    {0.0f, 1.0f, 0.0f, bottom, 0.0f, {128, 128, 128, 255}},
                };
                ((CPlayerObject *)player)->binocularOverlay->DrawPoly(v, 4, CSprite::Polygon);
            }
        } else {
            memcpy(TempVerts, LetterBoxVerts, sizeof(LetterBoxVerts));
            switch (letterboxStyle) {
            case 1:
            default:
                for (int i = 0; i < 24; ++i) {
                    float widthScale = CScreen::m_sWidthScale;
                    TempVerts[i].x *= widthScale;
                    float heightScale = CScreen::m_sHeightScale;
                    TempVerts[i].y *= heightScale;
                }
                break;
            case 2:
                letterboxState = 0;
                break;
            case 3:
            case 4: {
                float width = CScreen::m_sWidth;
                float height = CScreen::m_sHeight;
                width *= CScreen::m_sWidthScale;
                height *= CScreen::m_sHeightScale;
                float bar = letterboxPosition * letterboxHeight[0];
                TempVerts[0].x = 0.0f;
                TempVerts[0].y = 0.0f;
                TempVerts[1].x = width;
                TempVerts[1].y = 0.0f;
                TempVerts[2].x = width;
                TempVerts[2].y = bar;
                TempVerts[3].x = 0.0f;
                TempVerts[3].y = bar;
                TempVerts[4].x = 0.0f;
                TempVerts[4].y = height - bar;
                TempVerts[5].x = width;
                TempVerts[5].y = height - bar;
                TempVerts[6].x = width;
                TempVerts[6].y = height;
                TempVerts[7].x = 0.0f;
                TempVerts[7].y = height;
                break;
            }
            }
            blackSprite->DrawPoly(TempVerts, 4, CSprite::Polygon);
            blackSprite->DrawPoly(TempVerts + 4, 4, CSprite::Polygon);
        }
    }
    firstframe = 0;
}
