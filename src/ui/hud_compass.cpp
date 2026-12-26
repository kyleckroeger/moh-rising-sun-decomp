// CHeadsUpDisplay::UpdateCompassRotation damps the compass, turns it toward the player's facing by the
// shortest way and keeps the angle within half a turn; GetCompassPosition places it on screen. Part of the
// original HeadsUpDisplay.cpp. Both arms of the velocity update are written out because the compiled code
// merges them.
#include "HeadsUpDisplay.h"
#include "Screen.h"
#include "CVector3.h"
extern "C" float floorf(float);
extern "C" float sqrtf(float);
extern "C" float acosf(float);
extern int g_bInMultiplayerMode;
#include "HudDrawing.h"
inline float Dot(const CHeadsUpDisplay::SRect &a, const CVector3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline void Cross(CVector3 &out, const CVector3 &a, const CHeadsUpDisplay::SRect &b) {
    CVector3 r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    out.x = r.x;
    out.y = r.y;
    out.z = r.z;
}
void CHeadsUpDisplay::UpdateCompassRotation(CPlayerObject *player, float time) {
    if (!g_bInMultiplayerMode)
        for (int i = 0; i < time; i++)
            compassVelocity *= 0.95f;
    CVector3 forward;
    ((ISceneNode *)player)->GetForward(forward);
    float length = sqrtf(forward.LengthSquared());
    if (length != 0.0f)
        forward *= 1.0f / length;
    float angle = acosf(Dot(rect10, forward));
    if (unknown83c)
        angle += 3.1415927f;
    CVector3 cross;
    Cross(cross, forward, rect10);
    if (!(cross.x <= forward.x))
        angle = -angle;
    if (g_bInMultiplayerMode) {
        compassAngle = angle;
    } else {
        float difference = 0.0f;
        if (!(angle <= compassAngle)) {
            difference = angle - compassAngle;
            if (!(difference <= 3.1415927f))
                difference -= 6.2831855f;
        } else if (!(angle >= compassAngle)) {
            difference = angle - compassAngle;
            if (!(difference >= -3.1415927f))
                difference += 6.2831855f;
        }
        if (difference < 0.0f) {
            compassVelocity += difference;
            compassAngle += compassVelocity * time * 0.016683352f;
        } else if (!(difference <= 0.0f)) {
            compassVelocity += difference;
            compassAngle += compassVelocity * time * 0.016683352f;
        }
        float shown = compassAngle;
        float limit = 3.1415927f;
        float negLimit = -3.1415927f;
        if (!(shown <= limit)) {
            do
                shown -= 6.2831855f;
            while (shown > limit);
        }
        if (!(shown >= negLimit)) {
            do
                shown += 6.2831855f;
            while (shown < negLimit);
        }
        compassAngle = shown;
    }
}
void CHeadsUpDisplay::GetCompassPosition(float &x, float &y, float scale) {
    float left = g_viewport.left;
    float bottom = g_viewport.bottom;
    if (left == 0.0f)
        left = floorf(left * CScreen::m_2dXScale + CScreen::m_2dXDisp + 0.5f);
    if (bottom == CScreen::m_sHeight)
        bottom = floorf(bottom * CScreen::m_2dYScale + CScreen::m_2dYDisp + 0.5f);
    float half = scale * 0.5f;
    float offset = half * 96.0f;
    x = left + offset;
    y = bottom - offset;
}

// AI-assisted reconstruction from GR8E69. See docs/research/hud-drawing.md.
#include "ScriptRuntime.h"
#include <string.h>

extern _spritepolyvert CompassVerts[24];
void MathFunRotateAboutY(float *, float *, float);

// True while the player's health meter flashes. Name inferred.
static inline bool Flashing(HudPlayerState *p) { return p->flashTime > 0.0f; }

void CHeadsUpDisplay::DrawCompass() {
    if (unknown7d0 * unknown7c8 <= 0.0f)
        return;
    float xRatio = g_viewport.width / (int)CScreen::m_sWidth;
    float yRatio = g_viewport.height / CScreen::m_sHeight;
    float scale = 1.0f;
    if (g_bInMultiplayerMode && g_NumPlayers > 2)
        scale = 0.75f;
    if (g_bCoopMultiplayer) {
        xRatio = 1.0f;
        scale = 0.75f;
    }
    float fade = unknown7c8 * 255.0f;
    int alpha = (int)(unknown7d0 * fade);
    if (!g_bInMultiplayerMode) {
        memcpy(TempVerts, CompassVerts, sizeof(CompassVerts));
        for (int i = 0; i < 24; ++i) {
            _spritepolyvert &v = TempVerts[i];
            float *position = &v.x;
            position[0] -= 72.0f;
            position[1] -= 384.0f;
            MathFunRotateAboutY(&position[0], &position[1], compassAngle);
            if (g_bCoopMultiplayer) {
                float x = g_viewport.left + xRatio * 72.0f;
                float y = g_viewport.top + yRatio * 384.0f - 16.0f;
                position[0] = position[0] * scale + x;
                position[1] = position[1] * scale + y;
            } else {
                position[0] = (position[0] + 72.0f) * CScreen::m_sWidthScale;
                position[1] = (position[1] + 384.0f) * CScreen::m_sHeightScale;
            }
            v.color.a = alpha;
        }
        compassSprite->DrawPoly(TempVerts, 24, CSprite::Triangles);
    } else {
        float x, y;
        GetCompassPosition(x, y, compassScale);
        compassSprite->scaleHorizontal = compassSprite->scaleVertical = 0;
        float size = compassScale * 128.0f + 2.0f;
        DrawSprite(x, y, size, size, *compassSprite, CColor(128, 128, 128, alpha), true, compassAngle);
    }

    float health = 0.0f;
    BSObject *script = (BSObject *)player->GetScriptObject();
    if (script) {
        float *data = (float *)script->gameObject->GetScriptData();
        if (data)
            health = *data;
        if (unknown7c4 != health) {
            if (!(health >= 25.0f))
                SetCompassState(InterfaceStateOn);
            else
                SetCompassState(InterfaceStateUnknown);
        }
    }
    unknown7c4 = health;
    if (!g_bInMultiplayerMode) {
        memcpy(TempVerts, CompassVerts, sizeof(CompassVerts));
        for (int i = 0; i < 24; ++i) {
            float widthScale = CScreen::m_sWidthScale;
            TempVerts[i].x *= widthScale;
            float heightScale = CScreen::m_sHeightScale;
            TempVerts[i].y *= heightScale;
            float fade = unknown7c8 * 255.0f;
            TempVerts[i].color.a = (int)(unknown7d0 * fade);
        }
        compassEdgeSprite->DrawPoly(TempVerts, 24, CSprite::Triangles);
    } else {
        int hidden = (((HudPlayerState *)player)->flags >> 29) & 1;
        if (!hidden) {
            float x, y;
            GetCompassPosition(x, y, compassScale);
            healthSprite->scaleHorizontal = healthSprite->scaleVertical = 0;
            float fade = unknown7c8 * 255.0f;
            int opacity = (int)(unknown7d0 * fade);
            float size = compassScale * 128.0f;
            DrawSprite(x, y, size, size, *healthSprite, CColor(128, 128, 128, opacity), true, 0.0f);
        }
    }

    memcpy(TempVerts, CompassVerts, sizeof(CompassVerts));
    int red, green, blue;
    if (!(health > 33.0f)) {
        red = 160;
        green = 0;
        blue = 0;
    } else if (!(health > 67.0f)) {
        green = red = 144;
        blue = 0;
    } else {
        red = 0;
        green = 160;
        blue = 0;
    }
    for (int i = 0; i < 24; ++i) {
        if (g_bInMultiplayerMode) {
            float x, y;
            GetCompassPosition(x, y, compassScale);
            TempVerts[i].x = (TempVerts[i].x - 72.0f) * compassScale + x;
            TempVerts[i].y = (TempVerts[i].y - 384.0f) * compassScale + y;
        } else {
            float widthScale = CScreen::m_sWidthScale;
            float heightScale = CScreen::m_sHeightScale;
            TempVerts[i].x *= widthScale;
            TempVerts[i].y *= heightScale;
        }
        TempVerts[i].color.r = red;
        TempVerts[i].color.g = green;
        TempVerts[i].color.b = blue;
        float fade = unknown7c8 * 255.0f;
        TempVerts[i].color.a = (int)(unknown7d0 * fade);
        if (Flashing((HudPlayerState *)player)) {
            float flash = (unsigned int)((HudPlayerState *)player)->flashTime % 20 > 10 ? 1.0f : 0.0f;
            float fade = unknown7c8 * 255.0f;
            TempVerts[i].color.a = (int)(flash * fade);
        }
    }
    // The meter is an eight-triangle fan. Hide empty triangles and clip the next edge.
    if (!(health >= 100.0f) && !(health <= 0.0f)) {
        float segments = health * 0.08f;
        int full = (int)floorf(segments);
        int empty = 8 - full;
        float fraction = segments - full;
        if (empty > 0) {
            for (int j = 1; j < empty; ++j) {
                TempVerts[(j - 1) * 3].color.a = 0;
                TempVerts[(j - 1) * 3 + 1].color.a = 0;
                TempVerts[(j - 1) * 3 + 2].color.a = 0;
            }
            int i = empty - 1;
            float part = 1.0f - fraction;
            switch (i) {
            case 0:
            case 7: {
                float offset = part * 64.0f;
                TempVerts[i * 3 + 1].x += scale * offset;
                TempVerts[i * 3 + 1].u += part * 0.5f;
                break;
            }
            case 1:
            case 2: {
                float offset = part * 64.0f;
                TempVerts[i * 3 + 1].y += scale * offset;
                TempVerts[i * 3 + 1].v += part * 0.5f;
                break;
            }
            case 3:
            case 4: {
                float offset = part * 64.0f;
                TempVerts[i * 3 + 1].x -= scale * offset;
                TempVerts[i * 3 + 1].u -= part * 0.5f;
                break;
            }
            case 5:
            case 6: {
                float offset = part * 64.0f;
                TempVerts[i * 3 + 1].y -= scale * offset;
                TempVerts[i * 3 + 1].v -= part * 0.5f;
                break;
            }
            }
        }
    }
    if (g_bInMultiplayerMode)
        healthSprite->scaleHorizontal = healthSprite->scaleVertical = 0;
    if (!(health <= 0.0f))
        healthSprite->DrawPoly(TempVerts, 24, CSprite::Triangles);
}
