// AI-assisted reconstruction from GR8E69. See docs/research/hud-drawing.md.
#if defined(DECOMP_COMPARE)
#include "HudDrawing.h"
#include "GameSettings.h"
#include "AIBot.h"
#include <string.h>

extern int g_bTeamDM, g_NumBotsCreated;
extern CSprite *g_pSmallAlliedIcon, *g_pSmallJapaneseIcon;
extern _spritepolyvert DotSpriteVerts[4];
extern "C" float sqrtf(float);
extern "C" float cosf(float);
extern "C" float sinf(float);
float MathFunAtan2F(float, float);

struct CHeadsUpDisplay::RadarObject {
    CVector3 position;
    unsigned char team;
    char unknown[15];
};

// The HUD reads a settings word at 0x32034 + 20 * player index.
struct RadarOptions {
    char unknown[24];
    unsigned int flags;
};

// Inferred inline helper.
static inline float Scaled(float value, float factor) { return value * factor; }
static inline float Dot(const CVector3 &a, const CVector3 &b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

void CHeadsUpDisplay::DrawRadar() {
    static int bRadarBlips = 1;
    if (g_bCoopMultiplayer)
        return;
    unsigned char *options = (unsigned char *)g_GameSettings.profile + 0x3201c;
    options += player->GetPlayerIndex() * 20;
    if (!(((RadarOptions *)options)->flags & 0x80000) || !g_bTeamDM)
        return;
    CVector3 position, forward, right;
    player->GetForward(forward);
    player->GetPosition(position);
    player->GetRightward(right);
    int count = 0;
    for (int i = 0; i < g_NumPlayers; ++i) {
        IMovingSceneNode *other = (IMovingSceneNode *)g_scene.GetPlayer(i);
        if (!(((HudPlayerState *)other)->flags & 0x20000000) &&
            other->GetTeam() == player->GetTeam() && player != other) {
            CVector3 point;
            other->GetPosition(point);
            radarObjects[count].position = point;
            radarObjects[count].team = other->GetTeam();
            ++count;
        }
    }
    for (int i = 0; i < g_NumBotsCreated; ++i) {
        CBotObject *bot = g_BotMan.bots[i];
        IMovingSceneNode *other = (IMovingSceneNode *)bot;
        if (!(bot->GetHealth() <= 0.0f) && other->GetTeam() == player->GetTeam()) {
            CVector3 point;
            other->GetPosition(point);
            radarObjects[count].position = point;
            radarObjects[count].team = other->GetTeam();
            ++count;
        }
    }
    for (int i = 0; i < count; ++i) {
        const float half = 0.5f;
        float x, y;
        GetCompassPosition(x, y, compassScale);
        CVector3 delta = radarObjects[i].position;
        delta -= position;
        float distance = sqrtf(delta.LengthSquared());
        float length = sqrtf(delta.LengthSquared());
        if (length != 0.0f)
            delta *= 1.0f / length;
        distance *= 0.02f;
        if (!(distance <= 1.0f))
            distance = 1.0f;
        float angle = MathFunAtan2F(Dot(forward, delta), Dot(right, delta));
        float radius = Scaled(compassScale, half) * 96.0f;
        float across = cosf(angle);
        radius *= 0.7f;
        delta.x = x + distance * across * radius;
        delta.y = y + distance * sinf(angle) * radius;
        memcpy(TempVerts, DotSpriteVerts, sizeof(DotSpriteVerts));
        for (int j = 0; j < 4; ++j) {
            TempVerts[j].x += delta.x;
            TempVerts[j].y += delta.y;
            TempVerts[j].color.a = (int)(unknown7d0 * 128.0f * unknown7c8);
        }
        if (bRadarBlips) {
            float width = compassScale * 96.0f;
            width *= 0.06f;
            dotSprite->field1c = 0;
            dotSprite->field20 = 0;
            DrawSprite(delta.x, delta.y, width, width, *dotSprite, CColor(160, 160, 160, 192), true, 0.0f);
        } else {
            CSprite *icon = player->GetTeam() == 0 ? g_pSmallAlliedIcon : g_pSmallJapaneseIcon;
            icon->field1c = 0;
            icon->field20 = 0;
            icon->DrawPoly(TempVerts, 4, (CSprite::EPolyPrimType)5);
        }
    }
}
#endif
