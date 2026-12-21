// AI-assisted GR8E69 reconstruction. See docs/research/popup-loop.md.
#include "Objectives.h"
#include "Font.h"
#include "LevelPlayer.h"
#include "LoopViewport.h"
#include "PauseMenu.h"
#include "SceneNode.h"
#include "SpriteDraw.h"
#include <string.h>

extern int g_bCoopMultiplayer, g_bInMultiplayerMode;
extern int LocalCoopVerticalSplit;
extern float MP_PUM_TEXT_SCALE_X_2P, MP_PUM_TEXT_SCALE_Y_2P;
extern unsigned char maxPopupsPerViewport;

static inline float SnapY(float y) {
    return floorf(y * CScreen::m_2dYScale + CScreen::m_2dYDisp + 0.5f);
}

void PopUpMessageHandler::PopUpMessageHandler_Loop(float elapsed) {
    float left = 0.0f;
    float right = CScreen::m_sWidth;
    float subtitleTop = CScreen::m_sHeightScale * 322.0f;
    float bottom = CScreen::m_sHeightScale * 448.0f;
    int topView = g_viewport.top == 0.0f;
    if (!g_bCoopMultiplayer) {
        CFont *font = font644;
        font->snapY = topView;
        font->snapX = topView;
    }

    int padding = 2;
    float dt = elapsed * 0.016683351f;
    float scaleX = 1.0f, scaleY = 1.0f;
    if (g_bInMultiplayerMode || g_bCoopMultiplayer) {
        if (g_PauseScreen.paused)
            return;
        float sx = g_viewport.width / CScreen::m_sWidth;
        float sy = g_viewport.height / CScreen::m_sHeight;
        font644->GetScale(scaleX, scaleY);
        left = g_viewport.left;
        right = right * sx + left;
        subtitleTop = subtitleTop * sy + g_viewport.top;
        bottom = bottom * sy + g_viewport.top;
        if ((!LocalCoopVerticalSplit && (g_GameSettings.profile->field_32074 & 0x10000000)) ||
            (LocalCoopVerticalSplit && !(g_GameSettings.profile->field_32074 & 0x10000000))) {
            Clear();
            LocalCoopVerticalSplit = g_GameSettings.profile->verticalSplit;
        }
    }

    if (settings654) {
        int counts[4];
        memset(counts, 0, sizeof(counts));
        for (int i = 0; i < maxPopupsPerViewport; ++i) {
            PopUpMessage &message = popups[4][i];
            if (message.Available())
                continue;
            if (message.Get_viewportID() >= 0) {
                if (message.Get_viewportID() == g_viewport.view)
                    ++counts[message.Get_viewportID()];
            } else {
                for (int j = 0; j < 4; ++j)
                    ++counts[j];
            }
        }
        if (counts[g_viewport.view] > 0) {
            float extent;
            if (g_bInMultiplayerMode || g_bCoopMultiplayer)
                extent = counts[g_viewport.view] * lineHeight + lineHeight * 0.25f;
            else
                extent = counts[g_viewport.view] * lineHeight + lineHeight * 0.5f;
            float height;
            if (g_bCoopMultiplayer) {
                height = extent * CScreen::m_sHeightScale;
                if (LocalCoopVerticalSplit || topView)
                    height += 27.0f;
            } else {
                height = extent * CScreen::m_sHeightScale;
                if (topView)
                    height = SnapY(height);
            }

            _spritepolyvert vertices[4] = {
                {0, 0, left, 0, 0, {128, 128, 128, 192}},
                {1, 0, right, 0, 0, {128, 128, 128, 192}},
                {1, 1, right, height, 0, {128, 128, 128, 192}},
                {0, 1, left, height, 0, {128, 128, 128, 192}},
            };
            vertices[0].y += g_viewport.top;
            vertices[1].y += g_viewport.top;
            vertices[2].y += g_viewport.top;
            vertices[3].y += g_viewport.top;
            if (!g_bCoopMultiplayer) {
                CSprite *sprite = sprite64c;
                sprite->scaleVertical = 0;
                sprite->scaleHorizontal = 0;
            }
            sprite64c->DrawPoly(vertices, 4, CSprite::Polygon);
        }

        int subtitles = 0;
        for (int j = 0; j < maxPopupsPerViewport; ++j) {
            if (!popups[1][j].Available())
                ++subtitles;
        }
        if (subtitles > 0 && !g_scene.GetPlayer(0)->letterbox &&
            (!(g_bInMultiplayerMode || g_bCoopMultiplayer) || LocalCoopVerticalSplit || !topView)) {
            float top = subtitleTop;
            if (!g_bCoopMultiplayer)
                top = SnapY(top);
            else if (!LocalCoopVerticalSplit)
                top -= 20.0f;
            _spritepolyvert vertices[4] = {
                {0, 0, left, top, 0, {128, 128, 128, 192}},
                {1, 0, right, top, 0, {128, 128, 128, 192}},
                {1, 1, right, bottom, 0, {128, 128, 128, 192}},
                {0, 1, left, bottom, 0, {128, 128, 128, 192}},
            };
            if (!g_bCoopMultiplayer) {
                CSprite *sprite = sprite650;
                sprite->scaleVertical = 0;
                sprite->scaleHorizontal = 0;
            }
            sprite650->DrawPoly(vertices, 4, CSprite::Polygon);
        }
    }

    short newest = GetNewest(4);
    CColor saved;
    saved.r = 0;
    saved.g = 0;
    saved.b = 0;
    saved.a = 255;
    float savedX, savedY;
    if (g_bCoopMultiplayer) {
        font648->GetScale(savedX, savedY);
        font648->SetScale(MP_PUM_TEXT_SCALE_X_2P, MP_PUM_TEXT_SCALE_Y_2P);
        saved = font648->GetColor();
    }
    for (int group = 0; group <= 4; ++group) {
        for (int i = 0; i < maxPopupsPerViewport; ++i) {
            if (popups[group][i].Available())
                continue;
            if (popups[group][i].Get_viewportID() != g_viewport.view && popups[group][i].Get_viewportID() >= 0)
                continue;
            float x, y, width, height;
            switch (popups[group][i].Get_property()) {
            case 1:
                if (!settings654)
                    break;
                if (group != 1) {
                    if (g_scene.GetPlayer(0)->letterbox)
                        break;
                    if (!g_bInMultiplayerMode) {
                        if (i != newest) {
                            if (popups[group][i].Get_r() == 115)
                                font644->SetColor(CColor(115, 115, 100, 255));
                            else if (popups[group][i].Get_r() == 86) {
                                if (slots658[g_viewport.view] == -1 || popups[group][i].Get_messageID() == slots658[g_viewport.view])
                                    font644->SetColor(CColor(86, 86, 86, 255));
                                else
                                    font644->SetColor(CColor(80, 80, 80, 255));
                            } else
                                font644->SetColor(CColor(80, 80, 80, 255));
                        } else {
                            if (popups[group][i].Get_r() == 115)
                                font644->SetColor(CColor(115, 115, 100, 255));
                            else if (popups[group][i].Get_r() == 86) {
                                if (slots658[g_viewport.view] == -1 || popups[group][i].Get_messageID() == slots658[g_viewport.view])
                                    font644->SetColor(CColor(86, 86, 86, 255));
                                else
                                    font644->SetColor(CColor(80, 80, 80, 255));
                            } else
                                font644->SetColor(CColor(90, 90, 90, 255));
                        }
                    } else {
                        font644->SetColor(CColor(128, 128, 128, 255));
                    }
                    FONT_getrecta(font644->handle, (unsigned char *)popups[group][i].GetString(), &x, &y, &width, &height);
                    if (g_bInMultiplayerMode || g_bCoopMultiplayer) {
                        float vx = g_viewport.left + (g_viewport.width - width) * 0.5f;
                        float vy;
                        if (popups[group][i].Get_placement() == 4) {
                            int margin = (int)((padding + 1.0) * CScreen::m_sHeightScale);
                            vy = margin + (popups[group][i].Get_screenLocY() - margin) * scaleY + g_viewport.top;
                        } else {
                            vy = scaleY * (int)popups[group][i].Get_screenLocY() + g_viewport.top;
                        }
                        if (g_bCoopMultiplayer && (LocalCoopVerticalSplit || topView))
                            vy += 27.0f;
                        font644->DrawText(vx, vy, popups[group][i].GetString());
                    } else {
                        x = (int)popups[group][i].Get_screenLocX() - width * 0.5f;
                        y = popups[group][i].Get_screenLocY();
                        if (g_bCoopMultiplayer && (LocalCoopVerticalSplit || topView))
                            y += 27.0f;
                        font644->DrawText(x, y, popups[group][i].GetString());
                    }
                } else {
                    PopUpMessage *row = popups[1];
                    x = row[i].Get_screenLocX();
                    font648->SetColor(CColor(row[i].Get_r(), row[i].Get_g(), row[i].Get_b(), 255));
                    font648->DrawText(x, row[i].Get_screenLocY(), row[i].GetString());
                }
                break;
            case 4:
                popups[group][i].Scroll();
                break;
            // AddPopUpMessage maps properties 2 and 3 to 5 and 6.
            // These entries still age, but do not draw or scroll here.
            case 5:
            case 6:
                break;
            }
            CPauseMenu *pause = &g_PauseScreen;
            if (!pause->paused) {
                if (!(popups[group][i].Get_onScreenTime() >= 0.0f))
                    popups[group][i].Reset();
                popups[group][i].UpdateDisplayTime(dt);
            }
        }
    }
    if (g_bCoopMultiplayer) {
        font648->SetScale(savedX, savedY);
        font648->SetColor(saved);
    }
}
