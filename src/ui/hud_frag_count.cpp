// AI-assisted reconstruction from GR8E69. See docs/research/hud-drawing.md.
#include "HudDrawing.h"
#include "GameSettings.h"
#include "AIBot.h"
#include "Objectives.h"
#include <string.h>

// This is the 20-byte record consumed by the existing ScoreInfo sort.
// Its signed marker distinguishes the local player from everyone else.
struct ScoreInfo {
    char name[11];
    unsigned char team;
    int score;
    signed char localPlayer;
};
namespace _STL {
template <class Iterator> void sort(Iterator first, Iterator last);
}

extern ScoreInfo g_Scores[2][8];
extern int g_bTeamDM, g_NumBotsCreated, g_bMPEndLevel;
extern CSprite *g_pAlliedIcon, *g_pJapaneseIcon;
static const char measureName[] __attribute__((section(".rodata.score_format"), aligned(4))) = {'W', 0};

void CHeadsUpDisplay::DrawFragCount(bool endOfGame, bool backgroundOnly) {
    static float OnePlayer_Scale = 1.5f;
    static float FourPlayer_Scale = 1.0f;
    static float vertSpacing = 16.0f;
    static float fontScale = 0.75f;
    static float flagWidth = 30.0f;
    static float vertOffset_After_Flag = 20.0f;
    static int bSubtitleFont = 1;
    float left = g_viewport.left;
    float top = g_viewport.top;
    float viewWidth = g_viewport.width;
    float viewHeight = g_viewport.height;
    float centerX = left + viewWidth * 0.5f;
    float centerY = top + viewHeight * 0.5f;
    unsigned char alpha = backgroundOnly || (endOfGame && !g_bMPEndLevel) ? 255 : 176;
    DrawSprite(left, top, viewWidth, viewHeight,
               *blackSprite, CColor(128, 128, 128, alpha), false, 0.0f);
    if (backgroundOnly)
        return;

    int teamScore[2] = {0, 0};
    int count[2] = {0, 0};
    for (int team = 0; team < 2; ++team) {
        for (int i = 0; i < 8; ++i) {
            g_Scores[team][i].name[0] = 0;
            g_Scores[team][i].score = 0;
            g_Scores[team][i].team = 0;
            g_Scores[team][i].localPlayer = -1;
        }
    }
    SDMStats *stats = g_GameSettings.profile->dmStats;
    for (int i = 0; i < g_NumPlayers; ++i) {
        IMovingSceneNode *node = (IMovingSceneNode *)g_scene.GetPlayer(i);
        int id = node->GetPlayerIndex();
        int team = g_bTeamDM ? node->GetTeam() : 0;
        if (g_bTeamDM)
            teamScore[team] += stats[id].score;
        int index = count[team]++;
        if (!endOfGame && player == node)
            g_Scores[team][index].localPlayer = node->GetPlayerIndex();
        g_Scores[team][index].score = stats[id].score;
        g_Scores[team][index].team = node->GetTeam();
        strcpy(g_Scores[team][index].name, node->GetName());
    }
    for (int i = 0; i < g_NumBotsCreated; ++i) {
        IMovingSceneNode *node = (IMovingSceneNode *)g_BotMan.bots[i];
        int id = node->GetPlayerIndex();
        int team = g_bTeamDM ? node->GetTeam() : 0;
        if (g_bTeamDM)
            teamScore[team] += stats[id].score;
        int index = count[team]++;
        g_Scores[team][index].score = stats[id].score;
        g_Scores[team][index].team = node->GetTeam();
        strcpy(g_Scores[team][index].name, node->GetName());
    }

    if (g_bTeamDM) {
        ScoreInfo *first = g_Scores[0];
        int n = count[0];
        _STL::sort(first, first + n);
        n = count[1];
        first = g_Scores[1];
        _STL::sort(first, first + n);
    } else {
        _STL::sort(g_Scores[0], g_Scores[0] + count[0]);
    }

    float scale = OnePlayer_Scale;
    if (g_NumPlayers > 1)
        scale = FourPlayer_Scale;
    CFont *font = bSubtitleFont ? g_pPopUpMessageHandler->font648 : bulletText;
    CColor old = font->GetColor();
    float sx, sy, x, y, w, h;
    font->GetScale(sx, sy);
    font->SetScale(scale * fontScale, scale * fontScale);
    FONT_getrecta(font->handle, (const unsigned char *)measureName, &x, &y, &w, &h);
    float nameX = centerX - w * 11.0f;
    float scoreX = centerX + scale * 32.0f;
    int limit = g_GameSettings.profile->players[0].scoreLimit;
    if (g_bTeamDM) {
        float width = flagWidth * scale;
        float height = width * 0.5f;
        int teams = 0;
        if (count[0] > 0)
            ++teams;
        if (count[1] > 0)
            ++teams;
        float total = teams * (vertOffset_After_Flag * scale + height) +
                      (count[0] + count[1]) * vertSpacing * scale;
        float offset = 0.0f;
        if (!endOfGame) {
            offset = scale * 12.0f;
            if (top == 0.0f)
                offset += floorf(CScreen::m_2dYDisp + 0.5f);
        }
        float line = centerY - total * 0.5f + offset;
        int order[2];
        if (teamScore[0] >= teamScore[1]) {
            order[0] = 0;
            order[1] = 1;
        } else {
            order[0] = 1;
            order[1] = 0;
        }
        for (int i = 0; i < 2; ++i) {
            int team = order[i];
            if (!count[team])
                continue;
            CSprite *flag = team == 0 ? g_pAlliedIcon : g_pJapaneseIcon;
            DrawSprite(nameX - width - scale * 8.0f, line, width, height, *flag,
                       CColor(128, 128, 128, 128), false, 0.0f);
            float textOffset = (height - h) * 0.5f;
            font->SetColor(CColor(192, 192, 0, 255));
            if (limit > 0)
                font->DrawTextF(nameX, line + textOffset, "%4d/%d", teamScore[team], limit);
            else
                font->DrawTextF(nameX, line + textOffset, "%4d", teamScore[team]);
            line += vertOffset_After_Flag * scale;
            for (int j = 0; j < count[team]; ++j) {
                if (g_Scores[team][j].localPlayer == player->GetPlayerIndex())
                    font->SetColor(CColor(192, 192, 192, 255));
                else
                    font->SetColor(CColor(128, 128, 128, 255));
                font->DrawTextF(nameX, line, "%s", g_Scores[team][j].name);
                font->DrawTextF(scoreX, line, "%4d", g_Scores[team][j].score);
                line += vertSpacing * scale;
            }
            line += (vertOffset_After_Flag - vertSpacing) * scale;
        }
    } else {
        float line = centerY - count[0] * (vertSpacing * scale) * 0.5f;
        float height = h;
        float width = height + height;
        for (int i = 0; i < count[0]; ++i) {
            CSprite *flag = g_Scores[0][i].team == 0 ? g_pAlliedIcon : g_pJapaneseIcon;
            DrawSprite(nameX - width - scale * 8.0f, line, width, height, *flag,
                       CColor(128, 128, 128, 128), false, 0.0f);
            if (g_Scores[0][i].localPlayer == player->GetPlayerIndex())
                font->SetColor(CColor(192, 192, 192, 255));
            else
                font->SetColor(CColor(128, 128, 128, 255));
            font->DrawTextF(nameX, line, "%s", g_Scores[0][i].name);
            if (limit > 0)
                font->DrawTextF(scoreX, line, "%4d/%d", g_Scores[0][i].score, limit);
            else
                font->DrawTextF(scoreX, line, "%4d", g_Scores[0][i].score);
            line += vertSpacing * scale;
        }
    }
    font->SetColor(old);
    font->SetScale(sx, sy);
}
