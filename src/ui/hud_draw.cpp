// AI-assisted GR8E69 reconstruction. Frontline UserInterface.cpp by kyleckroeger
// and contributors (CC0) informed the control flow. See docs/research/hud-drawing.md.
#if defined(DECOMP_COMPARE)
#include "HudDrawing.h"
#include "HudPlayer.h"
#include "GameSettings.h"
extern "C" void *memcpy(void *, const void *, unsigned int);
extern "C" void *memset(void *, int, unsigned int, ...);

class CInputManager {
public:
    int GetValue(unsigned char, unsigned short) const;
};

extern CInputManager g_inputMgr;
extern int g_bMPEndLevel;
extern _spritepolyvert LetterBoxVerts[8];

static const float full[] __attribute__((section(".rodata.full"), aligned(4))) = {1.0f};
static const float letterboxHeight[] __attribute__((section(".rodata.letterbox"), aligned(4))) = {83.0f};

static inline int CrosshairEnabled(IMovingSceneNode *player) {
    int index = player->GetPlayerIndex();
    int profile = g_GameSettings.profile->profileIndex[index];
    return g_GameSettings.profile->profiles[profile].unknown_29;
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
                                _spritepolyvert v[4];
                                float left = g_viewport.left;
                                float top = g_viewport.top;
                                float right = g_viewport.left + g_viewport.width;
                                float bottom = g_viewport.top + g_viewport.height;
                                memset(v, 0, sizeof(*v));
                                v[0].x = left;
                                v[0].y = top;
                                v[0].color.r = 128;
                                v[0].color.g = 128;
                                v[0].color.b = 128;
                                v[0].color.a = 255;
                                memset(v + 1, 0, sizeof(*v));
                                v[1].u = full[0];
                                v[1].x = right;
                                v[1].y = top;
                                v[1].color.r = 128;
                                v[1].color.g = 128;
                                v[1].color.b = 128;
                                v[1].color.a = 255;
                                memset(v + 2, 0, sizeof(*v));
                                v[2].u = full[0];
                                v[2].v = full[0];
                                v[2].x = right;
                                v[2].y = bottom;
                                v[2].color.r = 128;
                                v[2].color.g = 128;
                                v[2].color.b = 128;
                                v[2].color.a = 255;
                                memset(v + 3, 0, sizeof(*v));
                                v[3].v = full[0];
                                v[3].x = left;
                                v[3].y = bottom;
                                v[3].color.r = 128;
                                v[3].color.g = 128;
                                v[3].color.b = 128;
                                v[3].color.a = 255;
                                if (g_NumPlayers == 2) {
                                    v[0].v = v[1].v = 0.2f;
                                    v[2].v = v[3].v = 0.8f;
                                } else if (g_NumPlayers > 2) {
                                    v[0].v = v[1].v = 0.2f;
                                    v[2].v = v[3].v = 0.8f;
                                    v[0].u = v[3].u = 0.2f;
                                    v[1].u = v[2].u = 0.8f;
                                }
                                weapon->aimOverlay->DrawPoly(v, 4, (CSprite::EPolyPrimType)5);
                            } else if (weapon->crosshair) {
                                CSprite *cursor = weapon->crosshair;
                                float scale = full[0];
                                if (g_bInMultiplayerMode && g_NumPlayers > 2)
                                    scale = 0.5f;
                                DrawSprite(g_viewport.left + g_viewport.width * 0.5f,
                                           g_viewport.top + g_viewport.height * 0.5f,
                                           cursor->width * scale, cursor->height * scale,
                                           *cursor, CColor(160, 160, 160, 255), true, 0.0f);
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
                            _spritepolyvert v[4];
                            float right = CScreen::m_sWidth;
                            float bottom = CScreen::m_sHeight;
                            memset(v, 0, sizeof(*v));
                            v[0].color.r = 128;
                            v[0].color.g = 128;
                            v[0].color.b = 128;
                            v[0].color.a = 255;
                            memset(v + 1, 0, sizeof(*v));
                            v[1].u = full[0];
                            v[1].x = right;
                            v[1].color.r = 128;
                            v[1].color.g = 128;
                            v[1].color.b = 128;
                            v[1].color.a = 255;
                            memset(v + 2, 0, sizeof(*v));
                            v[2].u = full[0];
                            v[2].v = full[0];
                            v[2].x = right;
                            v[2].y = bottom;
                            v[2].color.r = 128;
                            v[2].color.g = 128;
                            v[2].color.b = 128;
                            v[2].color.a = 255;
                            memset(v + 3, 0, sizeof(*v));
                            v[3].v = full[0];
                            v[3].y = bottom;
                            v[3].color.r = 128;
                            v[3].color.g = 128;
                            v[3].color.b = 128;
                            v[3].color.a = 255;
                            weapon->aimOverlay->DrawPoly(v, 4, (CSprite::EPolyPrimType)5);
                        } else if (weapon->crosshair) {
                            CSprite *cursor = weapon->crosshair;
                            cursor->Draw((int)CScreen::m_sWidth * 0.5f - cursor->width * 0.5f,
                                         CScreen::m_sHeight * 0.5f - cursor->height * 0.5f,
                                         CColor(128, 128, 128, 255));
                        }
                    }
                }
            } else if (((CPlayerObject *)player)->pathFlags & 0x01000000) {
                _spritepolyvert v[4];
                float right = CScreen::m_sWidth;
                float bottom = CScreen::m_sHeight;
                memset(v, 0, sizeof(*v));
                v[0].color.r = 128;
                v[0].color.g = 128;
                v[0].color.b = 128;
                v[0].color.a = 255;
                memset(v + 1, 0, sizeof(*v));
                v[1].u = full[0];
                v[1].x = right;
                v[1].color.r = 128;
                v[1].color.g = 128;
                v[1].color.b = 128;
                v[1].color.a = 255;
                memset(v + 2, 0, sizeof(*v));
                v[2].u = full[0];
                v[2].v = full[0];
                v[2].x = right;
                v[2].y = bottom;
                v[2].color.r = 128;
                v[2].color.g = 128;
                v[2].color.b = 128;
                v[2].color.a = 255;
                memset(v + 3, 0, sizeof(*v));
                v[3].v = full[0];
                v[3].y = bottom;
                v[3].color.r = 128;
                v[3].color.g = 128;
                v[3].color.b = 128;
                v[3].color.a = 255;
                ((CPlayerObject *)player)->binocularOverlay->DrawPoly(v, 4, (CSprite::EPolyPrimType)5);
            }
        } else {
            memcpy(TempVerts, LetterBoxVerts, sizeof(LetterBoxVerts));
            switch (letterboxStyle) {
            case 2:
                letterboxState = 0;
                break;
            case 3:
            case 4: {
                float width = CScreen::m_sWidth * CScreen::m_sWidthScale;
                float height = CScreen::m_sHeight * CScreen::m_sHeightScale;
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
            default:
                for (int i = 0; i < 24; ++i) {
                    TempVerts[i].x *= CScreen::m_sWidthScale;
                    TempVerts[i].y *= CScreen::m_sHeightScale;
                }
            }
            blackSprite->DrawPoly(TempVerts, 4, (CSprite::EPolyPrimType)5);
            blackSprite->DrawPoly(TempVerts + 4, 4, (CSprite::EPolyPrimType)5);
        }
    }
    firstframe = 0;
}
#endif
