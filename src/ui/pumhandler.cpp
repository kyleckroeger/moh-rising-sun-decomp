// pumhandler.cpp: the pop-up messages and subtitles on the screen, their queue and the tables their texts come from.
// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic reference. See docs/Objectives.md,
// docs/research/frontend-popup-display.md and docs/research/popup-loop.md.
#include "profile.h"
#include <map>
#include "DwiContainers.h"
#include "Sphere.h"
#include "GameObjects.h"
#include "CRC.h"
#include "FEString.h"
#include "FESimpleImage.h"
#include "FEImage.h"
#include "Objectives.h"
#include "PopUpMessage.h"
#include "SubtitleQueue.h"
#include "Color.h"
#include "Endian.h"
#include "Font.h"
#include "GameSettings.h"
#include "LevelPlayer.h"
#include "PauseMenu.h"
#include "SceneNode.h"
#include "Screen.h"
#include "SpriteDraw.h"
#include "StringCRC.h"
#include "Toilet.h"
#include "Viewport.h"
#include <stdio.h>
#include <string.h>

extern "C" int isdigit(int);
extern int g_NumPlayers, g_bInMultiplayerMode, g_bCoopMultiplayer;
void *TLT_LoadFileFromSystemBigFile(const char *, int *);
void ShutdownSubtitles();
void StartupSubtitles();
void PrintSubtitle(char *, float, CColor, PopUpMessageHandler *);

static float MP_PUM_TEXT_SCALE_X_2P = 0.9f;
static float MP_PUM_TEXT_SCALE_Y_2P = 0.8f;
static float MP_PUM_TEXT_SCALE_X_4P = 0.7f;
static float MP_PUM_TEXT_SCALE_Y_4P = 0.7f;
static int LocalCoopVerticalSplit = 0;
static int MAX_SUBTITLE_LINES = 4;
unsigned char maxPopupsPerViewport = 4;

PopUpMessageHandler::PopUpMessageHandler(char *a, char *b, char *c) {
    tables[0].Load(a, b, c);
    LevelFileContentsStruct_ *fonts = TLT_FindNextResourceByType((TLTResourceID)25, 0);
    char *font0 = (char *)TLT_LoadFileFromLevelBigFile((const char *)fonts->data[27]->value, 0);
    char *font1 = (char *)TLT_LoadFileFromLevelBigFile((const char *)fonts->data[2]->value, 0);
    CScreen *screen = CScreen::m_spScreen;
    font644 = new ("source/UserInterface/pumhandler.cpp:107") CFont(font0);
    font644->SetColor(CColor(63, 63, 63, 255));
    font644->SetScale(CScreen::m_sWidthScale, CScreen::m_sHeightScale);
    if (screen)
        font644->SetDepth(screen->GetDepthBufferMax());
    if (g_bInMultiplayerMode || g_bCoopMultiplayer) {
        switch (g_NumPlayers) {
        case 1:
            font644->SetScale(1.0f, 1.0f);
            break;
        case 2:
            if (g_bInMultiplayerMode)
                font644->SetScale(MP_PUM_TEXT_SCALE_X_4P, MP_PUM_TEXT_SCALE_Y_4P);
            else
                font644->SetScale(MP_PUM_TEXT_SCALE_X_2P, MP_PUM_TEXT_SCALE_Y_2P);
            break;
        case 3:
        case 4:
            font644->SetScale(MP_PUM_TEXT_SCALE_X_4P, MP_PUM_TEXT_SCALE_Y_4P);
            break;
        }
        for (int i = 3; i >= 0; i--)
            slots658[i] = -1;
    }
    float width;
    font644->GetRenderedSize("AWgjy", width, lineHeight);
    lineHeight += lineHeight * 0.05f;
    font648 = new ("source/UserInterface/pumhandler.cpp:148") CFont(font1);
    font648->SetColor(CColor(63, 63, 63, 128));
    font648->SetScale(CScreen::m_sWidthScale, CScreen::m_sHeightScale);
    if (screen)
        font648->SetDepth(screen->GetDepthBufferMax());
    if (!sprite64c)
        sprite64c = new ("source/UserInterface/pumhandler.cpp:158") CSprite("data\\popupBack.gsh", CSprite::SpriteLoadUnknown1);
    if (!sprite650)
        sprite650 = new ("source/UserInterface/pumhandler.cpp:164") CSprite("data\\popupSubtitleBack.gsh", CSprite::SpriteLoadUnknown1);
    settings654 = g_GameSettings.unknown_a8;
    if (g_bInMultiplayerMode && g_NumPlayers > 1)
        maxPopupsPerViewport = 2;
}

PopUpMessageHandler::~PopUpMessageHandler() { ShutdownPopUpMessageHandler(); }

void PopUpMessageHandler::LoadSubtitles(char *a, char *b, char *c) {
    tables[1].Load(a, b, c);
}

void PopUpMessageHandler::ShutdownPopUpMessageHandler() {
    delete font648;
    font648 = 0;
    delete sprite650;
    sprite650 = 0;
    delete sprite64c;
    sprite64c = 0;
    delete font644;
    font644 = 0;
}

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
        if ((!LocalCoopVerticalSplit && (g_GameSettings.profile->mpSetup.flags & 0x10000000)) ||
            (LocalCoopVerticalSplit && !(g_GameSettings.profile->mpSetup.flags & 0x10000000))) {
            Clear();
            // splitVertical, but sign-extended here, while the menu reads it as an unsigned bit.
            LocalCoopVerticalSplit = g_GameSettings.profile->mpSetup.flags << 3 >> 31;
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
        if (subtitles > 0 && !g_scene.GetPlayer(0)->hud.letterboxState &&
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
                    if (g_scene.GetPlayer(0)->hud.letterboxState)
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

unsigned short PopUpMessageHandler::GetOldest(unsigned char viewport) {
    unsigned short oldest = popups[viewport][0].Get_top();
    unsigned short index = 0;
    switch (viewport) {
    case 0:
    case 4:
        for (short i = 1; i < maxPopupsPerViewport; i++) {
            unsigned short top = popups[viewport][i].Get_top();
            if (top > oldest) {
                oldest = top;
                index = i;
            }
        }
        break;
    case 1:
    case 2:
        for (short i = 1; i < maxPopupsPerViewport; i++) {
            unsigned short top = popups[viewport][i].Get_top();
            if (top < oldest) {
                oldest = top;
                index = i;
            }
        }
        break;
    }
    popups[viewport][index].Reset();
    return index;
}

// The loop for viewports 1 and 2 reuses its counter in an inner loop, as the original does.
short PopUpMessageHandler::GetNewest(unsigned char viewport) {
    short result = -1;
    short i;
    short best;
    switch (viewport) {
    case 0:
    case 4:
        best = 2345;
        for (i = 0; i < maxPopupsPerViewport; i++) {
            if (!popups[viewport][i].Available()) {
                short top = popups[viewport][i].Get_top();
                if (top < best) {
                    best = top;
                    result = i;
                }
            }
        }
        break;
    case 1:
    case 2:
        best = 2345;
        for (i = 0; i < maxPopupsPerViewport; i++) {
            for (i = 1; i < maxPopupsPerViewport; i++) {
                short top = popups[viewport][i].Get_top();
                if (top < best) {
                    best = top;
                    result = i;
                }
            }
        }
        break;
    }
    return result;
}

short PopUpMessageHandler::CheckForEmptySlot(unsigned char viewport) {
    short i;
    short result;
    for (i = 0; i < maxPopupsPerViewport; i++) {
        if (popups[viewport][i].Available()) {
            result = i;
            goto done;
        }
    }
    if (viewport != 3)
        result = GetOldest(viewport);
    else
        result = -1;
done:
    return result;
}

void PopUpMessageHandler::UpdateScroll(unsigned char viewport, short id) {
    for (short i = 0; i < maxPopupsPerViewport; i++) {
        unsigned char property = popups[viewport][i].Get_property();
        if (!popups[viewport][i].Available() && popups[viewport][i].Get_viewportID() == id) {
            switch (property) {
            case 1:
                popups[viewport][i].Set_property(4);
                break;
            case 2:
                popups[viewport][i].Set_property(5);
                break;
            case 3:
                popups[viewport][i].Set_property(6);
                break;
            case 7:
                popups[viewport][i].Set_property(8);
                break;
            }
            popups[viewport][i].MoveTop();
        }
    }
}

void PopUpMessageHandler::AddPopUpMessage(char *text, unsigned char placement, unsigned short x,
                                        unsigned short y, unsigned char property, float time,
                                        unsigned char size, unsigned char r, unsigned char g,
                                        unsigned char b, unsigned char alpha, int viewport, short id) {
    static int lastUsedSlotOnTop = -1;
    static char lastString[60];
    if (placement == 4 && !strncmp(lastString, text, 59) && lastUsedSlotOnTop >= 0) {
        char *existing = popups[placement][lastUsedSlotOnTop].GetString();
        if (existing && *existing) {
            popups[placement][lastUsedSlotOnTop].Set_onScreenTime(time);
            return;
        }
    }
    short slot = CheckForEmptySlot(placement);
    if (placement == 4) {
        lastUsedSlotOnTop = slot;
        if (strlen(text) > 59) text[59] = 0;
        strncpy(lastString, text, 60);
    }
    if (slot == -1) return;
    UpdateScroll(placement, viewport);
    if ((g_bInMultiplayerMode || g_bCoopMultiplayer) && viewport < 0) time *= g_NumPlayers;
    popups[placement][slot].SetString(text);
    popups[placement][slot].Set_placement(placement);
    popups[placement][slot].Set_rgba(r, g, b, alpha);
    popups[placement][slot].Set_viewportID(viewport);
    popups[placement][slot].Set_messageID(id);
    switch (placement) {
    case 0:
        popups[placement][slot].Set_screenLocs((int)(CScreen::m_sWidthScale * 320.0f),
                                                (int)(CScreen::m_sHeightScale * 144.0f));
        popups[placement][slot].Set_top((int)(CScreen::m_sHeightScale * 144.0f));
        popups[placement][slot].Set_bottom((int)(CScreen::m_sHeightScale * 120.0f));
        popups[placement][slot].Set_placement(0);
        break;
    case 1: {
        PopUpMessage &message = popups[placement][slot];
        message.Set_screenLocs((int)(CScreen::m_sWidthScale * 93.0),
                               (int)(CScreen::m_sHeightScale * 401.0));
        int top;
        if (g_bCoopMultiplayer && !(g_GameSettings.profile->mpSetup.flags & 0x10000000))
            top = (int)(CScreen::m_sHeightScale * 412.0);
        else top = (int)(CScreen::m_sHeightScale * 401.0);
        message.Set_top(top);
        popups[placement][slot].Set_bottom((int)(CScreen::m_sHeightScale * 425.0));
        popups[placement][slot].Set_placement(1);
        break;
    }
    case 2:
        popups[placement][slot].Set_screenLocs((int)(CScreen::m_sWidthScale * 128.0f),
                                                (int)(CScreen::m_sHeightScale * 296.0f));
        popups[placement][slot].Set_top((int)(CScreen::m_sHeightScale * 296.0f));
        popups[placement][slot].Set_bottom((int)(CScreen::m_sHeightScale * 320.0f));
        popups[placement][slot].Set_placement(2);
        break;
    case 3:
        popups[placement][slot].Set_screenLocs(x, y);
        break;
    case 4: {
        int offset = 2;
        popups[placement][slot].Set_screenLocs((int)(CScreen::m_sWidthScale * 320.0f),
                                                (int)(CScreen::m_sHeightScale * (offset + 1.0)));
        popups[placement][slot].Set_top((int)(CScreen::m_sHeightScale * (offset + 1.0)));
        popups[placement][slot].Set_bottom((int)(CScreen::m_sHeightScale * 89.0));
        popups[placement][slot].Set_placement(4);
        break;
    }
    default: {
        int offset = 2;
        popups[placement][slot].Set_screenLocs((int)(CScreen::m_sWidthScale * 320.0f),
                                                (int)(CScreen::m_sHeightScale * (offset + 1.0)));
        break;
    }
    }
    switch (property) {
    case 1: property = 4; break;
    case 2: property = 5; break;
    case 3: property = 6; break;
    case 7: property = 8; break;
    }
    popups[placement][slot].Set_property(property);
    popups[placement][slot].Set_onScreenTime(time);
    popups[placement][slot].Set_textSize(size);
    popups[placement][slot].ChangeAvailability(0);
}

void PopUpMessageHandler::Clear() {
    for (int viewport = 0; viewport <= 4; viewport++) {
        for (int i = 0; i < maxPopupsPerViewport; i++) {
            if (!popups[viewport][i].Available())
                popups[viewport][i].Reset();
        }
    }
}

// Repeats a message's settings with new text.
void PromptUserMessage(char *text, PopUpMessageHandler *handler, PopUpMessage *message) {
    unsigned char placement = message->Get_placement();
    unsigned short x = message->Get_screenLocX();
    unsigned short y = message->Get_screenLocY();
    unsigned char property = message->Get_property();
    float time = message->Get_onScreenTime();
    unsigned char r = message->Get_r();
    unsigned char g = message->Get_g();
    unsigned char b = message->Get_b();
    short viewport = message->Get_viewportID();
    short id = message->Get_messageID();
    handler->AddPopUpMessage(text, placement, x, y, property, time, 22, r, g, b, 70, viewport, id);
}

// Stand-ins, both of them. Frontline has the first function here, for a message of the table by its number, with a fixed
// time and place. The original's constants show Rising Sun's times and places instead. The second supplies the 20.0f.
bool PromptUserMessage(unsigned int id, PopUpMessageHandler *handler) {
    char *text = (char *)handler->tables[0].GetString(id);
    if (!text)
        return false;
    float time;
    if (g_bCoopMultiplayer)
        time = 3.5f;
    else if (g_bInMultiplayerMode)
        time = 1.0f;
    else
        time = 5.0f;
    int offset = 2;
    handler->AddPopUpMessage(text, 4, (int)(CScreen::m_sWidthScale * 320.0f), (int)(CScreen::m_sHeightScale * (offset + 1.0)),
                             1, time, 22, 63, 63, 63, 128, -1, -1);
    return true;
}

float RemovedFunction() { return CScreen::m_sHeightScale * 20.0f; }

dwi::list<QueuedSubtitle> g_subtitle_queue;
int g_subtitle_queue_initialized = 0;

void StartupSubtitles() {
    g_subtitle_queue.reserve(20);
    g_subtitle_queue_initialized = 1;
}

// Empties the subtitle queue and rebuilds it in place.
void ShutdownSubtitles() {
    dwi::list<QueuedSubtitle> *queue = &g_subtitle_queue;
    queue->~list();
    if (queue)
        new (queue) dwi::list<QueuedSubtitle>;
    g_subtitle_queue_initialized = 0;
}

void RestartSubtitles() {
    ShutdownSubtitles();
    StartupSubtitles();
}

// Counts down each queued subtitle's delay, shows it as a pop-up when the delay runs out, and removes it when its time is
// up.
void UpdateSubtitles(float elapsed) {
    if (!g_PauseScreen.paused) {
        float step = elapsed * 0.0166833512f;
        dwi::list<QueuedSubtitle>::iterator it(0);
        if (!g_subtitle_queue_initialized)
            StartupSubtitles();
        for (it = g_subtitle_queue.begin(); it != g_subtitle_queue.end();) {
            QueuedSubtitle &subtitle = *it;
            if (!subtitle.shown) {
                if (!(subtitle.delay >= step)) {
                    subtitle.time -= step - subtitle.delay;
                    (*it).delay = 0.0f;
                    PrintSubtitle((*it).text, (*it).time, (*it).color, g_pPopUpMessageHandler);
                    (*it).shown = 1;
                } else {
                    subtitle.delay -= step;
                }
                ++it;
            } else {
                subtitle.time -= step;
                if (!((*it).time >= 0.0f))
                    it = g_subtitle_queue.erase(it);
                else
                    ++it;
            }
        }
    }
}

// Shows subtitle text at a fixed spot.
void PrintSubtitle(char *text, float time, CColor color, PopUpMessageHandler *handler) {
    unsigned short x = (unsigned short)(int)(CScreen::m_sWidthScale * 93.0);
    unsigned short y = (unsigned short)(int)(CScreen::m_sHeightScale * 401.0);
    handler->AddPopUpMessage(text, 1, x, y, 1, time, 22, color.r, color.g, color.b, color.a, -1, -1);
}

static inline int SkipSubtitle(unsigned int crc) {
    static unsigned int crcs[] = {
        GetStringCRC("Plane_Bullet_Impact"), GetStringCRC("tank_turret_move_lp")
    };
    static int numCrcs = sizeof(crcs) / sizeof(crcs[0]);
    for (int i = 0; i < numCrcs; ++i) {
        if (crc == crcs[i])
            return 1;
    }
    return 0;
}

int GetSubtitleIndexFromCRC(unsigned int crc) {
    if (SkipSubtitle(crc))
        return -1;
    return g_pPopUpMessageHandler->tables[1].GetIndexFromCRC(crc);
}

static inline void InsertSubtitle(dwi::list<QueuedSubtitle> &queue,
                                  dwi::list_node<QueuedSubtitle> *position,
                                  const QueuedSubtitle &line) {
    queue.insert(position, line);
}

int DisplaySubtitle(int id, CColor color) {
    static char strError[256];
    if (id < 0) return 0;
    const char *text = g_pPopUpMessageHandler->tables[1].GetString(id);
    if (!text || *text != '^') {
        int enabled = 0;
        for (int i = 0; i < g_NumPlayers && !enabled; ++i) {
            if (g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[i]].languageSelected)
                enabled = 1;
        }
        if (!enabled) return 0;
    }

    float lines = MAX_SUBTITLE_LINES;
    float lineTime = 1.5f;
    float duration = lines * lineTime;
    if (!text) {
        memset(strError, 0, 256);
        sprintf(strError, "DisplaySubtitle: No message found for index # %d.\n", id);
        return 0;
    }
    if (*text == '^') ++text;
    bool full = false;
    if (!g_subtitle_queue_initialized) {
        g_subtitle_queue.reserve(20);
        g_subtitle_queue_initialized = 1;
    }

    int previous = g_subtitle_queue.count;
    float delay = 0.0f;
    const char *next = text;
    while (text && *text) {
        float nextDelay = delay;
        next = strpbrk(text, "[\\");
        const char *end;
        if (next && next - text < 40) {
            end = next;
            // Check the span before looking one character back, even for an empty line.
            goto CheckSpace;
            do {
                --end;
            CheckSpace:
                if (end <= text) break;
            } while (end[-1] == ' ');

            // The numeric loop tests a flag that the original never sets.
            bool done = false;
            const char *marker;
            goto CheckMarker;
            do {
                switch (*next++) {
                case ' ':
                    break;
                case '\\':
                    if (*next == 'n') ++next;
                    break;
                case '[': {
                    float scale = 1.0f;
                    int fraction = 0;
                    float seconds = 0.0f;
                    do {
                        if (isdigit(*next)) {
                            int digit = *next - '0';
                            if (fraction) {
                                scale *= 0.1;
                                seconds += scale * digit;
                            } else seconds = seconds * 10.0f + digit;
                        } else if (*next == '.') fraction = 1;
                        else break;
                        ++next;
                    } while (!done);
                    nextDelay = seconds;
                    if (*next == ']') ++next;
                    break;
                }
                }
            CheckMarker:
                // A single pass gives ProDG the original register order for the
                // marker lookup and the numeric loop flag.
                do {
                    marker = strchr(" \\[", *next);
                } while (false);
            } while (marker);
        } else {
            int length = strlen(text);
            if (length > 40) {
                end = text + 40;
                const char *limit = end;
                while (end > text && *--end != ' ') {}
                if (end == text) end = next = limit;
                else next = end + 1;
            } else end = next = text + length;
        }
        if (end != text) {
            QueuedSubtitle line;
            int length = end - text;
            strncpy(line.text, text, length);
            line.text[length] = 0;
            line.unknown00 = delay;
            line.time = duration;
            line.color = color;
            full = g_subtitle_queue.size() == 20;
            if (!full)
                InsertSubtitle(g_subtitle_queue, &g_subtitle_queue.head, line);
        }
        delay = nextDelay;
        text = next;
    }

    float ends[20];
    float start = 0.0f;
    int i = 0;
    for (dwi::list<QueuedSubtitle>::iterator it = g_subtitle_queue.begin();
         it != g_subtitle_queue.end(); ++it, ++i) {
        if (i < previous) {
            ends[i] = (*it).delay + (*it).time;
        } else {
            (*it).time = duration;
            if (i < MAX_SUBTITLE_LINES) (*it).delay = 0.0f;
            else (*it).delay = ends[i - MAX_SUBTITLE_LINES];
            if (i == previous) start = (*it).delay;
            if (!((*it).delay >= (*it).unknown00 + start))
                (*it).delay = (*it).unknown00 + start;
            if (i == 0) (*it).time = MAX_SUBTITLE_LINES * lineTime;
            else if (!((*it).delay <= ends[i - 1])) (*it).time = MAX_SUBTITLE_LINES * lineTime;
            else (*it).time = ends[i - 1] + lineTime - (*it).delay;
            ends[i] = (*it).delay + (*it).time;
        }
    }
    return 1;
}

CUserMessageTable::CUserMessageTable() {
    records = 0;
    field08 = 0;
    field04 = 0;
    crcTable = 0;
    count = 0;
}

CUserMessageTable::~CUserMessageTable() {
    Unload();
}

void CUserMessageTable::Load(char *strings, char *lengths, char *names) {
    if (Loaded())
        return;
    field04 = TLT_LoadFileFromSystemBigFile(strings, 0);
    field08 = TLT_LoadFileFromSystemBigFile(lengths, 0);
    if (!field04 || !field08) {
        Unload();
        return;
    }
    CreateUMStructFromFile();
    if (names && count > 0) {
        char *source = (char *)TLT_LoadFileFromSystemBigFile(names, 0);
        if (source) {
            crcTable = (unsigned int *)DWI_alloc("source/UserInterface/pumhandler.cpp:1374", count * 4, 1024);
            int index = 0;
            // The target assumes short, whitespace-terminated names.
            char token[128];
            char *out = token;
            memset(token, 0, 128);
            while (*source != ' ' && *source != '\t' && *source != '\n' && *source != '\r')
                *out++ = *source++;
            while (index < count && token[0]) {
                char *end = strpbrk(token, " \t\n\r");
                if (end)
                    *end = 0;
                crcTable[index++] = GetStringCRC(token);
                if (index == count)
                    break;
                while (*source == ' ' || *source == '\t' || *source == '\n' || *source == '\r')
                    ++source;
                memset(token, 0, 128);
                out = token;
                while (*source != ' ' && *source != '\t' && *source != '\n' && *source != '\r')
                    *out++ = *source++;
            }
        }
    }
}

void CUserMessageTable::Unload() {
    if (records)
        delete[] records;
    records = 0;
    if (field04)
        field04 = 0;
    if (field08)
        field08 = 0;
    if (crcTable) {
        delete[] crcTable;
        crcTable = 0;
    }
    count = 0;
}

int CUserMessageTable::Loaded() const {
    int loaded = 0;
    if (field04 && field08 && records)
        loaded = 1;
    return loaded;
}

const char *CUserMessageTable::GetString(int index) {
    if (index >= 0 && index < count)
        return records[index].text;
    return 0;
}

int CUserMessageTable::GetIndexFromCRC(unsigned int crc) {
    if (!crcTable)
        return -1;
    for (int i = 0; i < count; i++) {
        if (crcTable[i] == crc)
            return i;
    }
    return -1;
}

const char *CUserMessageTable::GetStringFromCRC(unsigned int crc) {
    int index = GetIndexFromCRC(crc);
    if (index < 0)
        return 0;
    return GetString(index);
}

int CUserMessageTable::GetStringLength(int index) {
    if (index < count)
        return records[index].length;
    return 0;
}

void CUserMessageTable::CreateUMStructFromFile() {
    char *lengths = (char *)field08;
    char *text = (char *)field04;
    int offset = 2;
    count = *(unsigned short *)lengths;
    unsigned short i = count;
    ChangeEndian(i);
    count = i;
    records = (CUserMessageRecord *)DWI_alloc("source/UserInterface/pumhandler.cpp:1541",
                                              count * sizeof(CUserMessageRecord), 1024);
    for (i = 0; i < count; ++i) {
        unsigned short length = *(unsigned short *)(lengths + offset);
        offset += 2;
        ChangeEndian(length);
        records[i].field06 = 0;
        records[i].text = text;
        records[i].length = length;
        text += length;
    }
}

void ReplacePromptIfNecessary(int prompt, int &replacement) {
    if (prompt == 471)
        replacement = 472;
    else if (prompt == 469)
        replacement = 470;
}
