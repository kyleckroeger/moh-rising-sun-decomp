// AI-assisted reconstruction from GR8E69. See docs/research/hud-drawing.md.
#include "HudDrawing.h"
#include "HudPlayer.h"
#include <string.h>

extern _spritepolyvert AmmoSpriteVerts[4], GrenadeSpriteVerts[4];

// The co-op layout rescales a single-player quad about its center. Both
// the top edge and the bottom relative to that top edge lose eleven pixels.
static inline void PositionAmmoIcon(CSprite *sprite, float left, float top, float size,
                                    float scale, float xRatio, float yRatio, float dx, float dy) {
    if (g_bCoopMultiplayer) {
        int width = (int)((TempVerts[1].x - TempVerts[0].x) * scale);
        float halfY = yRatio * 0.5f;
        float halfX = xRatio * 0.5f;
        float y = g_viewport.top + (TempVerts[0].y + TempVerts[3].y) * halfY + yRatio * dy;
        float x = g_viewport.left + (TempVerts[0].x + TempVerts[1].x) * halfX + xRatio * dx;
        int height = (int)((TempVerts[3].y - TempVerts[0].y) * scale);
        x -= width * 0.5f;
        y -= height * 0.5f;
        y -= 11.0f;
        TempVerts[0].x = TempVerts[3].x = x;
        TempVerts[1].x = TempVerts[2].x = x + width;
        float bottom = y + height - 11.0f;
        TempVerts[0].y = y;
        TempVerts[1].y = y;
        TempVerts[2].y = TempVerts[3].y = bottom;
    } else if (g_bInMultiplayerMode) {
        TempVerts[0].x = TempVerts[3].x = left;
        TempVerts[1].x = TempVerts[2].x = left + size;
        TempVerts[0].y = TempVerts[1].y = top;
        TempVerts[2].y = TempVerts[3].y = top + size;
        sprite->scaleHorizontal = sprite->scaleVertical = 0;
    }
    sprite->DrawPoly(TempVerts, 4, CSprite::Polygon);
}

void CHeadsUpDisplay::DrawBulletStats() {
    if (!((CPlayerObject *)player)->GetCurrentWeapon() || (((CPlayerObject *)player)->pathFlags & 0x8000))
        return;

    char text[80];
    float right, bottom, oldX, oldY;
    float textY = 0.0f;
    float clipX = 0.0f;
    float iconY = 0.0f;
    float clipWidth = 0.0f;
    float textHeight = 0.0f;
    float reserveWidth = 0.0f;
    float dummy;
    float digitWidth = 0.0f;
    float ammoX = 0.0f;
    float reserveX = 0.0f;
    float grenadeX = 0.0f;
    float countX = 0.0f;
    float x;
    float y;
    float width;
    float height;
    float size = 48.0f;
    GetBulletStatsRightBottom(right, bottom);
    if (((CPlayerObject *)player)->GetCurrentWeapon()->crc == (int)0xafaa5cf9)
        return;
    float xRatio = g_viewport.width / (int)CScreen::m_sWidth;
    float yRatio = g_viewport.height / CScreen::m_sHeight;
    float scale = 1.0f;
    if (g_bInMultiplayerMode || g_bCoopMultiplayer) {
        if (g_NumPlayers > 2)
            scale = 0.75f;
        size *= scale;
    }
    float dx = g_NumPlayers > 2 ? -15.0f : 0.0f;
    float dy = 0.0f;
    CWeapon *grenades = ((CPlayerObject *)player)->thrownWeapon;

    if (((CPlayerObject *)player)->GetCurrentWeapon()->weaponClass != 20) {
        unsigned short clip = ((CPlayerObject *)player)->GetCurrentWeaponClipAmoCount();
        unsigned short reserve = ((CPlayerObject *)player)->GetCurrentWeaponReserveAmoCount();
        float fade = unknown7c8 * 255.0f;
        int opacity = (int)(unknown7d4 * fade);
        bulletText->SetColor(CColor(255, 255, 255, opacity));
        bulletText->GetScale(oldX, oldY);
        bulletText->SetScale(scale, scale);
        if (g_bInMultiplayerMode) {
            bulletText->GetRenderedSize("888", clipWidth, textHeight);
            bulletText->GetRenderedSize("888", reserveWidth, dummy);
            bulletText->GetRenderedSize("8", digitWidth, dummy);
        }
        sprintf(text, "%d", clip);
        float coopY = dy;
        FONT_getrecta(bulletText->handle, (const unsigned char *)text, &x, &y, &width, &height);
        bulletText->GetRenderedSize(text, width, height);
        if (g_bInMultiplayerMode) {
            textY = bottom - textHeight - 4.0f;
            iconY = bottom - size - 2.0f;
            ammoX = right - reserveWidth - size - 2.0f;
            grenadeX = ammoX - size - clipWidth - 2.0f;
            reserveX = ammoX + size;
            clipX = ammoX - 2.0f;
            countX = grenadeX - 2.0f;
        }
        if (g_bCoopMultiplayer) {
            float coopX = g_viewport.left + ((dx + 495.0f) * CScreen::m_sWidthScale) * xRatio;
            float line = 400.0f * CScreen::m_sHeightScale;
            coopY = g_viewport.top + line * yRatio;
            bulletText->DrawText(coopX - width, coopY - 20.0f, text);
        } else if (g_bInMultiplayerMode) {
            bulletText->snapX = bulletText->snapY = 0;
            int justification = bulletText->GetJustification();
            bulletText->SetJustification(1);
            bulletText->DrawText(clipX, textY, text);
            bulletText->SetJustification(justification);
        } else {
            bulletText->DrawText(CScreen::m_sWidthScale * 506.0f - width,
                                 CScreen::m_sHeightScale * 400.0f, text);
        }

        if (g_bCoopMultiplayer) {
            sprintf(text, "%d", reserve);
            float reserveY = coopY - 20.0f;
            float coopX = g_viewport.left + (dx + 554.0f) * CScreen::m_sWidthScale * xRatio;
            bulletText->DrawText(coopX, reserveY, text);
            if (grenades) {
                sprintf(text, "%d", ((CPlayerObject *)player)->GetNumGrenades());
                FONT_getrecta(bulletText->handle, (const unsigned char *)text, &x, &y, &width, &height);
                coopX = g_viewport.left + ((dx + 349.0f) * CScreen::m_sWidthScale) * xRatio;
                bulletText->DrawText(coopX - width, reserveY, text);
            }
        } else if (g_bInMultiplayerMode) {
            sprintf(text, "%2d", reserve);
            int justification = bulletText->GetJustification();
            bulletText->SetJustification(0);
            bulletText->DrawText(reserveX, textY, text);
            bulletText->SetJustification(justification);
            if (grenades) {
                sprintf(text, "%d", ((CPlayerObject *)player)->GetNumGrenades());
                int saved = bulletText->GetJustification();
                bulletText->SetJustification(1);
                bulletText->DrawText(countX, textY, text);
                bulletText->SetJustification(saved);
            }
        } else {
            sprintf(text, "%d", reserve);
            bulletText->DrawText(CScreen::m_sWidthScale * 554.0f, CScreen::m_sHeightScale * 400.0f, text);
            if (grenades) {
                sprintf(text, "%d", ((CPlayerObject *)player)->GetNumGrenades());
                bulletText->DrawText(CScreen::m_sWidthScale * 408.0f, CScreen::m_sHeightScale * 400.0f, text);
            }
        }
    }

    CSprite *ammo = (CSprite *)((CPlayerObject *)player)->GetCurrentBulletSprite();
    if (ammo) {
        memcpy(TempVerts, AmmoSpriteVerts, sizeof(AmmoSpriteVerts));
        for (int i = 0; i < 4; ++i) {
            TempVerts[i].color.a = (int)((unsigned int)TempVerts[0].color.a * unknown7d4 * unknown7c8);
            TempVerts[i].x *= CScreen::m_sWidthScale;
            TempVerts[i].y *= CScreen::m_sHeightScale;
        }
        PositionAmmoIcon(ammo, ammoX, iconY, size, scale, xRatio, yRatio, dx, dy);
    }
    if (grenades) {
        CSprite *icon = (CSprite *)grenades->GetBulletSprite();
        if (icon) {
            memcpy(TempVerts, GrenadeSpriteVerts, sizeof(GrenadeSpriteVerts));
            for (int i = 0; i < 4; ++i) {
                TempVerts[i].color.a = (int)((unsigned int)TempVerts[0].color.a * unknown7d4 * unknown7c8);
                TempVerts[i].x *= CScreen::m_sWidthScale;
                TempVerts[i].y *= CScreen::m_sHeightScale;
            }
            PositionAmmoIcon(icon, grenadeX, iconY, size, scale, xRatio, yRatio, dx, dy);
        }
    }
}
