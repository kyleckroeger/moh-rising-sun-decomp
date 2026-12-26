// HeadsUpDisplay.cpp: one player's compass, health, ammunition, radar, scores and letterbox, and the place and time
// stamps at a level's start. AI-assisted GR8E69 reconstruction with Medal of Honor: Frontline as a semantic reference.
// Frontline's UserInterface.cpp by kyleckroeger and contributors (CC0) informed the control flow and the stamps.
// The names of the file's variables come from the symbol table. See docs/research/hud-drawing.md and docs/Rendering.md.
#include "profile.h"
#include <map>
#include "DwiContainers.h"
#include "Sphere.h"
#include "GameObjects.h"
#include "FEString.h"
#include "FESimpleImage.h"
#include "FEImage.h"
#include "CRC.h"
#include "HeadsUpDisplay.h"
#include "PlayerObject.h"
#include "Color.h"
#include "CVector3.h"
#include "Font.h"
#include "ScoreInfo.h"
#include "Screen.h"
#include "Viewport.h"
#include "Sprite.h"
#include "AIBot.h"
#include "AITargeting.h"
#include "GameSettings.h"
#include "MathFun.h"
#include "Objectives.h"
#include "PauseMenu.h"
#include "ScriptRuntime.h"
#include "Shell.h"
#include "SoundAliasEvent.h"
#include "Toilet.h"
#include <algorithm>
#include <math.h>
#include <stdio.h>
#include <string.h>

extern int g_NumPlayers, g_NumBotsCreated;
extern int g_bInMultiplayerMode, g_bCoopMultiplayer, g_bTeamDM, g_bMPEndLevel;
void MathFunRotateAboutY(float *, float *, float);
float MathFunAtan2F(float, float);
unsigned int GetStringCRC(const char *);
void InitTimeStampStuff();
void ResetTimeStampStuff();
void DisplayLandmarkStamp(float);
void DisplayTimeStamp(float);
void FadeTheXFilesText(float);

struct _spritepolyvert {
    float u, v, x, y, z;
    struct { unsigned char r, g, b, a; } color;
};

// The text state of the place and time stamps. Member names follow the Frontline counterparts' variables.
struct XFilesState {
    char landmark[64];            // +0x000
    char timestamp[64];           // +0x040
    char landmarkDisplayText[64]; // +0x080
    char timestampDisplayText[64]; // +0x0c0
    float alpha;                  // +0x100
    float frame;                  // +0x104
    int landmarkMarker;           // +0x108
    int timestampMarker;          // +0x10c
    int displayLandmark;          // +0x110
    int displayTimestamp;         // +0x114
    int doneParsingLandmark;      // +0x118
    int doneParsingTimestamp;     // +0x11c
    int doneFading;               // +0x120
    int doneShowing;              // +0x124
};

// No surviving function uses the values named s_unknown; the numbers are their addresses' ends.
CSprite *g_pAlliedIcon = 0;
CSprite *g_pJapaneseIcon = 0;
CSprite *g_pSmallAlliedIcon = 0;
CSprite *g_pSmallJapaneseIcon = 0;
CSprite *CHeadsUpDisplay::healthSprite = 0;
CSprite *CHeadsUpDisplay::compassSprite = 0;
static CSprite *s_unknown5300 = 0;
CSprite *CHeadsUpDisplay::compassEdgeSprite = 0;
CSprite *CHeadsUpDisplay::hitMeterSprite = 0;
CSprite *CHeadsUpDisplay::blackSprite = 0;
CSprite *CHeadsUpDisplay::dotSprite = 0;
CSprite *CHeadsUpDisplay::greySprite = 0;
CSprite *CHeadsUpDisplay::starSprite = 0;
CSprite *CHeadsUpDisplay::circleSprite = 0;
CFont *CHeadsUpDisplay::bulletText = 0;
int CHeadsUpDisplay::bulletTextCount = 0;
static int s_unknown5328 = 0;
static int s_unknown532c = 0;
static CFont *timestampFont = 0;
static int s_unknown5334 = 1;
static int s_unknown5338[5] = {424, 448, 472, 496, 516};
CHeadsUpDisplay::RadarObject CHeadsUpDisplay::radarObjects[8];
static XFilesState XFiles;
static _spritepolyvert TempVerts[24];
ScoreInfo g_Scores[2][8];

static _spritepolyvert LetterBoxVerts[8] = {
    {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, {128, 128, 128, 255}},
    {1.0f, 0.0f, 640.0f, 0.0f, 0.0f, {128, 128, 128, 255}},
    {1.0f, 1.0f, 640.0f, 83.0f, 0.0f, {128, 128, 128, 255}},
    {0.0f, 1.0f, 0.0f, 83.0f, 0.0f, {128, 128, 128, 255}},
    {0.0f, 0.0f, 0.0f, 364.0f, 0.0f, {128, 128, 128, 255}},
    {1.0f, 0.0f, 640.0f, 364.0f, 0.0f, {128, 128, 128, 255}},
    {1.0f, 1.0f, 640.0f, 448.0f, 0.0f, {128, 128, 128, 255}},
    {0.0f, 1.0f, 0.0f, 448.0f, 0.0f, {128, 128, 128, 255}},
};
// The compass and hit triangles share a 128-pixel square around (72, 384), as fans that go clockwise.
static _spritepolyvert CompassVerts[24] = {
    {0.5f, 0.5f, 72.0f, 384.0f, 0.0f, {128, 128, 128, 255}},
    {0.5f, 0.0f, 72.0f, 320.0f, 0.0f, {128, 128, 128, 255}},
    {1.0f, 0.0f, 136.0f, 320.0f, 0.0f, {128, 128, 128, 255}},
    {0.5f, 0.5f, 72.0f, 384.0f, 0.0f, {128, 128, 128, 255}},
    {1.0f, 0.0f, 136.0f, 320.0f, 0.0f, {128, 128, 128, 255}},
    {1.0f, 0.5f, 136.0f, 384.0f, 0.0f, {128, 128, 128, 255}},
    {0.5f, 0.5f, 72.0f, 384.0f, 0.0f, {128, 128, 128, 255}},
    {1.0f, 0.5f, 136.0f, 384.0f, 0.0f, {128, 128, 128, 255}},
    {1.0f, 1.0f, 136.0f, 448.0f, 0.0f, {128, 128, 128, 255}},
    {0.5f, 0.5f, 72.0f, 384.0f, 0.0f, {128, 128, 128, 255}},
    {1.0f, 1.0f, 136.0f, 448.0f, 0.0f, {128, 128, 128, 255}},
    {0.5f, 1.0f, 72.0f, 448.0f, 0.0f, {128, 128, 128, 255}},
    {0.5f, 0.5f, 72.0f, 384.0f, 0.0f, {128, 128, 128, 255}},
    {0.5f, 1.0f, 72.0f, 448.0f, 0.0f, {128, 128, 128, 255}},
    {0.0f, 1.0f, 8.0f, 448.0f, 0.0f, {128, 128, 128, 255}},
    {0.5f, 0.5f, 72.0f, 384.0f, 0.0f, {128, 128, 128, 255}},
    {0.0f, 1.0f, 8.0f, 448.0f, 0.0f, {128, 128, 128, 255}},
    {0.0f, 0.5f, 8.0f, 384.0f, 0.0f, {128, 128, 128, 255}},
    {0.5f, 0.5f, 72.0f, 384.0f, 0.0f, {128, 128, 128, 255}},
    {0.0f, 0.5f, 8.0f, 384.0f, 0.0f, {128, 128, 128, 255}},
    {0.0f, 0.0f, 8.0f, 320.0f, 0.0f, {128, 128, 128, 255}},
    {0.5f, 0.5f, 72.0f, 384.0f, 0.0f, {128, 128, 128, 255}},
    {0.0f, 0.0f, 8.0f, 320.0f, 0.0f, {128, 128, 128, 255}},
    {0.5f, 0.0f, 72.0f, 320.0f, 0.0f, {128, 128, 128, 255}},
};
static _spritepolyvert standardCenteredVerts[4] = {
    {0.0f, 0.0f, -0.5f, -0.5f, 0.0f, {128, 128, 128, 255}},
    {1.0f, 0.0f, 0.5f, -0.5f, 0.0f, {128, 128, 128, 255}},
    {1.0f, 1.0f, 0.5f, 0.5f, 0.0f, {128, 128, 128, 255}},
    {0.0f, 1.0f, -0.5f, 0.5f, 0.0f, {128, 128, 128, 255}},
};
static _spritepolyvert standardTopLeftVerts[4] = {
    {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, {128, 128, 128, 255}},
    {1.0f, 0.0f, 1.0f, 0.0f, 0.0f, {128, 128, 128, 255}},
    {1.0f, 1.0f, 1.0f, 1.0f, 0.0f, {128, 128, 128, 255}},
    {0.0f, 1.0f, 0.0f, 1.0f, 0.0f, {128, 128, 128, 255}},
};
static _spritepolyvert DotSpriteVerts[4] = {
    {0.0f, 0.0f, -4.0f, -4.0f, 0.0f, {128, 128, 128, 255}},
    {1.0f, 0.0f, 4.0f, -4.0f, 0.0f, {128, 128, 128, 255}},
    {1.0f, 1.0f, 4.0f, 4.0f, 0.0f, {128, 128, 128, 255}},
    {0.0f, 1.0f, -4.0f, 4.0f, 0.0f, {128, 128, 128, 255}},
};
static _spritepolyvert AmmoSpriteVerts[4] = {
    {0.0f, 0.0f, 506.0f, 380.0f, 0.0f, {128, 128, 128, 255}},
    {1.0f, 0.0f, 554.0f, 380.0f, 0.0f, {128, 128, 128, 255}},
    {1.0f, 1.0f, 554.0f, 428.0f, 0.0f, {128, 128, 128, 255}},
    {0.0f, 1.0f, 506.0f, 428.0f, 0.0f, {128, 128, 128, 255}},
};
static _spritepolyvert GrenadeSpriteVerts[4] = {
    {0.0f, 0.0f, 360.0f, 380.0f, 0.0f, {128, 128, 128, 255}},
    {1.0f, 0.0f, 408.0f, 380.0f, 0.0f, {128, 128, 128, 255}},
    {1.0f, 1.0f, 408.0f, 428.0f, 0.0f, {128, 128, 128, 255}},
    {0.0f, 1.0f, 360.0f, 428.0f, 0.0f, {128, 128, 128, 255}},
};
static _spritepolyvert HitSpriteVerts[4][3] = {
    {{0.5f, 0.5f, 72.0f, 384.0f, 0.0f, {128, 128, 128, 255}},
     {0.0f, 0.0f, 8.0f, 320.0f, 0.0f, {128, 128, 128, 255}},
     {1.0f, 0.0f, 136.0f, 320.0f, 0.0f, {128, 128, 128, 255}}},
    {{0.5f, 0.5f, 72.0f, 384.0f, 0.0f, {128, 128, 128, 255}},
     {1.0f, 0.0f, 136.0f, 320.0f, 0.0f, {128, 128, 128, 255}},
     {1.0f, 1.0f, 136.0f, 448.0f, 0.0f, {128, 128, 128, 255}}},
    {{0.5f, 0.5f, 72.0f, 384.0f, 0.0f, {128, 128, 128, 255}},
     {1.0f, 1.0f, 136.0f, 448.0f, 0.0f, {128, 128, 128, 255}},
     {0.0f, 1.0f, 8.0f, 448.0f, 0.0f, {128, 128, 128, 255}}},
    {{0.5f, 0.5f, 72.0f, 384.0f, 0.0f, {128, 128, 128, 255}},
     {0.0f, 1.0f, 8.0f, 448.0f, 0.0f, {128, 128, 128, 255}},
     {0.0f, 0.0f, 8.0f, 320.0f, 0.0f, {128, 128, 128, 255}}},
};
static int s_unknown594c = 2;
static int bReady = 0;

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
            if (!(player->flags.hideWeapon)) {
                if (g_bInMultiplayerMode || g_bCoopMultiplayer) {
                    if (!g_bMPEndLevel) {
                        CPlayerWeaponObject *weapon = player->GetCurrentPlayerWeapon();
                        int ammo = -1;
                        int aiming = (player->pathFlags >> 27) & 1;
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
                        if ((!(player->pathFlags & 0x4000) && !aiming) || reloading) {
                            DrawBulletStats();
                            DrawCompass();
                            DrawHitStatus();
                            if (weapon && (weapon->flags & 0x40000000))
                                DrawWeaponName(weapon->weaponName);
                        }
                        if (g_bInMultiplayerMode)
                            DrawTimeRemaining();
                        if (weapon && ((player->pathFlags & 0x08000000) || CrosshairEnabled(player)) &&
                            (!weapon->weapon->reloading || !ammo)) {
                            if (weapon->aimOverlay && (player->pathFlags & 0x08000000)) {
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
                        if ((!(player->pathFlags & 0x4000) && !aiming) || reloading)
                            DrawRadar();
                        if (g_bInMultiplayerMode &&
                            (player->flags.headingOverride ||
                             g_inputMgr.GetValue(player->GetPlayerIndex(), 21)))
                            DrawFragCount(false, false);
                    }
                    DrawViewportEdge();
                } else {
                    CPlayerWeaponObject *weapon = player->GetCurrentPlayerWeapon();
                    int ammo = -1;
                    int aiming = (player->pathFlags >> 27) & 1;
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
                    if ((!(player->pathFlags & 0x4000) && !aiming) || reloading) {
                        DrawBulletStats();
                        DrawCompass();
                        DrawHitStatus();
                        if (weapon && (weapon->flags & 0x40000000))
                            DrawWeaponName(weapon->weaponName);
                    }
                    if (weapon && ((player->pathFlags & 0x08000000) || CrosshairEnabled(player)) &&
                            (!weapon->weapon->reloading || !ammo)) {
                        if (weapon->aimOverlay && (player->pathFlags & 0x08000000)) {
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
            } else if (player->pathFlags & 0x01000000) {
                float right = CScreen::m_sWidth;
                float bottom = CScreen::m_sHeight;
                _spritepolyvert v[4] = {
                    {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, {128, 128, 128, 255}},
                    {1.0f, 0.0f, right, 0.0f, 0.0f, {128, 128, 128, 255}},
                    {1.0f, 1.0f, right, bottom, 0.0f, {128, 128, 128, 255}},
                    {0.0f, 1.0f, 0.0f, bottom, 0.0f, {128, 128, 128, 255}},
                };
                player->binocularOverlay->DrawPoly(v, 4, CSprite::Polygon);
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
                float bar = letterboxPosition * 83.0f;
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
        CPlayerObject *node = g_scene.GetPlayer(i);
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
    FONT_getrecta(font->handle, (const unsigned char *)"W", &x, &y, &w, &h);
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

void CHeadsUpDisplay::GetBulletStatsRightBottom(float &right, float &bottom) {
    right = g_viewport.right;
    bottom = g_viewport.bottom;
    if (right == (int)CScreen::m_sWidth)
        right = floorf(right * CScreen::m_2dXScale + CScreen::m_2dXDisp + 0.5f);
    if (bottom == CScreen::m_sHeight)
        bottom = floorf(bottom * CScreen::m_2dYScale + CScreen::m_2dYDisp + 0.5f);
}

void CHeadsUpDisplay::DrawWeaponName(const char *name) {
    if (name[0]) {
        CFont *font = g_pPopUpMessageHandler->font648;
        float right, bottom;
        GetBulletStatsRightBottom(right, bottom);
        CColor oldColor = font->GetColor();
        float alpha = unknown7c8 * 255.0f;
        font->SetColor(CColor(255, 255, 255, (int)(unknown7d8 * alpha)));
        float scale = 1.0f;
        float aspect = g_viewport.height / CScreen::m_sHeight;
        float scaleX, scaleY;
        font->GetScale(scaleX, scaleY);
        if (g_bInMultiplayerMode || g_bCoopMultiplayer)
            font->SetScale(CScreen::m_sWidthScale, CScreen::m_sHeightScale);
        else
            font->SetScale(CScreen::m_sWidthScale, CScreen::m_sHeightScale);
        float x, y, w, h;
        FONT_getrecta(font->handle, (const unsigned char *)name, &x, &y, &w, &h);
        if (!g_bInMultiplayerMode && !g_bCoopMultiplayer) {
            x = (int)CScreen::m_sWidth - w - CScreen::m_sWidthScale * 56.0f;
            font->DrawText(x, CScreen::m_sHeightScale * 356.0f, name);
        } else if (g_bInMultiplayerMode) {
            font->GetRenderedSize(name, w, h);
            x = right - 8.0f;
            y = bottom - h - scale * 48.0f - 2.0f;
            unsigned int justification = font->GetJustification();
            font->SetJustification(1);
            font->snapY = 0;
            font->snapX = 0;
            font->DrawText(x, y, name);
            font->SetJustification(justification);
        } else {
            x = g_viewport.right - w - CScreen::m_sWidthScale * 56.0f;
            float verticalOffset = aspect * 356.0f;
            y = CScreen::m_sHeightScale * verticalOffset + g_viewport.top - 32.0f;
            font->DrawText(x, y, name);
        }
        font->SetScale(scaleX, scaleY);
        font->SetColor(oldColor);
    }
}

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
    if (!player->GetCurrentWeapon() || (player->pathFlags & 0x8000))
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
    if (player->GetCurrentWeapon()->crc == (int)0xafaa5cf9)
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
    CWeapon *grenades = player->thrownWeapon;

    if (player->GetCurrentWeapon()->weaponClass != 20) {
        unsigned short clip = player->GetCurrentWeaponClipAmoCount();
        unsigned short reserve = player->GetCurrentWeaponReserveAmoCount();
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
                sprintf(text, "%d", player->GetNumGrenades());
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
                sprintf(text, "%d", player->GetNumGrenades());
                int saved = bulletText->GetJustification();
                bulletText->SetJustification(1);
                bulletText->DrawText(countX, textY, text);
                bulletText->SetJustification(saved);
            }
        } else {
            sprintf(text, "%d", reserve);
            bulletText->DrawText(CScreen::m_sWidthScale * 554.0f, CScreen::m_sHeightScale * 400.0f, text);
            if (grenades) {
                sprintf(text, "%d", player->GetNumGrenades());
                bulletText->DrawText(CScreen::m_sWidthScale * 408.0f, CScreen::m_sHeightScale * 400.0f, text);
            }
        }
    }

    CSprite *ammo = (CSprite *)player->GetCurrentBulletSprite();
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

// UpdateCompassRotation damps the compass, turns it toward the player's facing by the shortest way and keeps the angle
// within half a turn. Both arms of the velocity update are written out because the compiled code merges them.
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
    player->GetForward(forward);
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

// True while the player's health meter flashes. Name inferred.
static inline bool Flashing(CPlayerObject *p) { return p->spawnProtectTime > 0.0f; }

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
        bool hidden = player->flags.headingOverride;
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
        if (Flashing(player)) {
            float flash = (unsigned int)player->spawnProtectTime % 20 > 10 ? 1.0f : 0.0f;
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

void CHeadsUpDisplay::DrawHitStatus() {
    // This discarded comparison makes ProDG set up the flag address before
    // the loop index. The first load still occurs at the first active vertex.
    const bool nonBooleanMode = g_bInMultiplayerMode != static_cast<bool>(g_bInMultiplayerMode);
    (void)nonBooleanMode;

    const float limit = 1.0f;
    for (int i = 0; i < 4; ++i) {
        if (!(hitStatus[i] <= 0.0f)) {
            memcpy(TempVerts, HitSpriteVerts[i], sizeof(HitSpriteVerts[i]));
            float fade = unknown7d0 * unknown7c8;
            float opacity = hitStatus[i];
            if (!(opacity <= limit))
                opacity = limit;
            for (int j = 0; j < 3; ++j) {
                TempVerts[j].color.a = (int)(fade * opacity * 255.0f);
                if (g_bInMultiplayerMode) {
                    float x, y;
                    GetCompassPosition(x, y, compassScale);
                    TempVerts[j].x = (TempVerts[j].x - 72.0f) * compassScale + x;
                    TempVerts[j].y = (TempVerts[j].y - 384.0f) * compassScale + y;
                } else {
                    const float widthScale = CScreen::m_sWidthScale;
                    const float heightScale = CScreen::m_sHeightScale;
                    TempVerts[j].x *= widthScale;
                    TempVerts[j].y *= heightScale;
                }
            }
            if (g_bInMultiplayerMode)
                hitMeterSprite->scaleHorizontal = hitMeterSprite->scaleVertical = 0;
            hitMeterSprite->DrawPoly(TempVerts, 3, CSprite::Triangles);
        }
    }
}

void CHeadsUpDisplay::UpdateHitStatus(float elapsed) {
    float step = elapsed * 0.0166833512f;
    for (int i = 0; i < 4; i++) {
        if (!(hitStatus[i] <= 0.0f)) {
            hitStatus[i] -= step;
            if (!(hitStatus[i] >= 0.0f))
                hitStatus[i] = 0.0f;
        }
    }
}

void CHeadsUpDisplay::ChangeHitStatus(unsigned int direction) {
    direction--;
    if (direction <= 3)
        hitStatus[direction] = 3.0f;
}

void CHeadsUpDisplay::UpdateCompass(float elapsed) {
    if (g_PauseScreen.paused || g_PauseScreen.inMenu)
        return;
    float step = elapsed * 0.0166833512f;
    if (compassState == 0) {
        if (unknown808 == 0) {
            float fade = compassTime = MathFunClamp(compassTime - step, 0.0f, 4.5f);
            if (fade > 1.0f)
                fade = 1.0f;
            unknown7d0 = fade * unknown7c8;
        } else {
            unknown7d0 = unknown7c8;
        }
    } else if (compassState == 1) {
        float time = compassTime - step;
        compassTime = time;
        if (!(time > 0.0f)) {
            compassTime = 0.0f;
            unknown7d0 = unknown7c8;
        } else {
            unknown7d0 = unknown7c8 * (cosf(pulsePhase) * 0.5f + 0.5f);
        }
        float rumble = unknown80c - step;
        unknown80c = rumble;
        if (!(rumble > 0.0f)) {
            g_inputMgr.SetFeedback(player->GetPlayerIndex(), 9, 0, 0.0125f, 0.25f);
            unknown80c = 1.0f;
        }
    }
}

void CHeadsUpDisplay::UpdateWeaponName(float elapsed) {
    float fade = unknown7ec = MathFunClamp(unknown7ec - elapsed * 0.0166833512f, 0.0f, 4.5f);
    if (fade > 1.0f)
        fade = 1.0f;
    unknown7d8 = fade * unknown7c8;
}

void CHeadsUpDisplay::UpdateAmmo(float elapsed) {
    float step = elapsed * 0.0166833512f;
    if (ammoState == 0) {
        if (unknown808 == 0) {
            float fade = ammoTime = MathFunClamp(ammoTime - step, 0.0f, 4.5f);
            if (fade > 1.0f)
                fade = 1.0f;
            unknown7d4 = fade * unknown7c8;
        } else {
            unknown7d4 = unknown7c8;
        }
    } else if (ammoState == 1) {
        ammoTime = 1.0f;
        unknown7d4 = unknown7c8 * (cosf(pulsePhase) * 0.5f + 0.5f);
    }
}

void CHeadsUpDisplay::Update(float elapsed) {
    pulsePhase += elapsed * 0.104824588f;
    if (pulsePhase > 6.2831855f)
        pulsePhase -= 6.2831855f;
    if (unknown7cc > 0.0f)
        unknown7cc -= elapsed * 0.0166833512f;
    if (unknown7cc >= 1.0f)
        unknown7c8 = 0.0f;
    else if (unknown7cc > 0.0f)
        unknown7c8 = 1.0f - unknown7cc;
    else
        unknown7c8 = 1.0f;
    if (unknown808)
        ammoTime = compassTime = 1.0f;

    float health = 0.0f;
    BSObject *script = (BSObject *)player->GetScriptObject();
    float *data = 0;
    if (script)
        data = (float *)script->gameObject->GetScriptData();
    if (data)
        health = *data;

    int reserve = player->GetCurrentWeaponReserveAmoCount();
    int clip = player->GetCurrentWeaponClipAmoCount();
    CWeapon *weapon = player->GetCurrentWeapon();
    int grenades = player->GetNumGrenades();
    if (lastWeapon && weapon != lastWeapon)
        unknown7ec = ammoTime = 4.5f;
    if (lastReserveAmmo || lastClipAmmo || lastGrenades) {
        if (reserve != lastReserveAmmo || clip != lastClipAmmo || grenades != lastGrenades)
            ammoTime = 4.5f;
    }
    if (lastHealth != 0.0f && health != lastHealth)
        compassTime = 4.5f;

    UpdateCompass(elapsed);
    UpdateCompassRotation(player, elapsed);
    UpdateAmmo(elapsed);
    UpdateHitStatus(elapsed);
    UpdateWeaponName(elapsed);

    lastHealth = health;
    lastReserveAmmo = player->GetCurrentWeaponReserveAmoCount();
    lastClipAmmo = player->GetCurrentWeaponClipAmoCount();
    lastWeapon = player->GetCurrentWeapon();
    lastGrenades = grenades;

    if (letterboxState) {
        switch (letterboxStyle) {
        case 1:
            break;
        case 2:
            letterboxState = 0;
            break;
        case 3:
            letterboxPosition += letterboxRate * elapsed;
            if (letterboxPosition >= 1.0f)
                letterboxPosition = 1.0f;
            break;
        case 4:
            letterboxPosition += letterboxRate * elapsed;
            if (letterboxPosition <= 0.0f)
                letterboxPosition = 0.0f;
            break;
        }
    }
}

void CHeadsUpDisplay::LetterboxTransition(float time, _LetterboxTransitionStyle style) {
    letterboxState = 0;
    letterboxPosition = 1.0f;
    letterboxRate = 0.0f;
    letterboxStyle = style;
    if (time == 0.0)
        time = 1.0f;
    switch (style) {
    case 0:
    default:
        letterboxState = 0;
        break;
    case 2:
        letterboxState = 0;
        break;
    case 1:
        letterboxState = style;
        break;
    case 3:
        letterboxState = 1;
        letterboxPosition = 0.0f;
        letterboxRate = 1.0f / time;
        break;
    case 4:
        letterboxState = 1;
        letterboxPosition = 1.0f;
        letterboxRate = -(1.0f / time);
        break;
    }
}

void CHeadsUpDisplay::SetCompassState(InterfaceState state) {
    if (state == InterfaceStateOn)
        compassTime = 5.0f;
    else
        compassTime = 4.5f;
    compassState = state;
}

void CHeadsUpDisplay::SetAmmoState(InterfaceState state) {
    ammoState = state;
    ammoTime = 4.5f;
}

void CHeadsUpDisplay::DrawTimeRemaining() {
    float x, y, width, height, sx, sy;
    char text[80];
    int minutes = (int)floorf(minutesRemaining);
    int seconds = (int)((minutesRemaining - minutes) * 60.0f);
    if (g_bInMultiplayerMode && !(minutesRemaining <= 0.0f)) {
        sprintf(text, "%02d:%02d", minutes, seconds);
        CColor old = bulletText->GetColor();
        bulletText->GetScale(sx, sy);
        bulletText->SetColor(CColor(160, 160, 160, 255));
        bulletText->SetScale(timerScale, timerScale);
        bulletText->GetRenderedSize("88.88", width, height);
        GetCompassPosition(x, y, compassScale);
        float wide = 96.0f;
        x += (wide * compassScale) * 0.5f;
        y = g_viewport.bottom;
        if (y == CScreen::m_sHeight)
            y = floorf(y * CScreen::m_2dYScale + CScreen::m_2dYDisp + 0.5f);
        y = y - height - 4.0f;
        bulletText->DrawText(x, y, text);
        bulletText->SetScale(sx, sy);
        bulletText->SetColor(old);
    }
}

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
        CPlayerObject *other = g_scene.GetPlayer(i);
        if (!(other->flags.headingOverride) &&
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
    const float half = 0.5f;
    for (int i = 0; i < count; ++i) {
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
        float radius = Scaled(compassScale * half, 96.0f);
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
            dotSprite->scaleVertical = 0;
            dotSprite->scaleHorizontal = 0;
            DrawSprite(delta.x, delta.y, width, width, *dotSprite, CColor(160, 160, 160, 192), true, 0.0f);
        } else {
            CSprite *icon = player->GetTeam() == 0 ? g_pSmallAlliedIcon : g_pSmallJapaneseIcon;
            icon->scaleVertical = 0;
            icon->scaleHorizontal = 0;
            icon->DrawPoly(TempVerts, 4, CSprite::Polygon);
        }
    }
}

void InitTimeStampStuff() {
    LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)25, 0);
    char *file = (char *)TLT_LoadFileFromLevelBigFile((const char *)resource->data[2]->value, 0);
    timestampFont = new ("source/UserInterface/HeadsUpDisplay.cpp:3237") CFont(file);
    ResetTimeStampStuff();
}

void ResetTimeStampStuff() {
    if (timestampFont) {
        timestampFont->SetColor(CColor(0x80, 0x80, 0x80, 0x80));
        timestampFont->SetScale(CScreen::m_sWidthScale, CScreen::m_sHeightScale);
        if (CScreen::m_spScreen)
            timestampFont->SetDepth(CScreen::m_spScreen->GetDepthBufferMax());
    }
    XFiles.frame = 0.0f;
    memset(XFiles.landmark, 0, 64);
    memset(XFiles.timestamp, 0, 64);
    memset(XFiles.landmarkDisplayText, 0, 64);
    memset(XFiles.timestampDisplayText, 0, 64);
    XFiles.alpha = 128.0f;
    XFiles.landmarkMarker = 0;
    XFiles.timestampMarker = 0;
    XFiles.displayLandmark = 0;
    XFiles.displayTimestamp = 0;
    XFiles.doneParsingLandmark = 0;
    XFiles.doneParsingTimestamp = 0;
    XFiles.doneFading = 0;
    XFiles.doneShowing = 0;
}

void SetLandmarkStampString(const char *text) {
    if (text) {
        strncpy(XFiles.landmark, text, 63);
        XFiles.landmark[63] = 0;
        XFiles.displayLandmark = 1;
        if (strcmp(text, " ") == 0) {
            XFiles.landmark[0] = 0;
            XFiles.doneParsingLandmark = 1;
        }
    } else {
        XFiles.landmark[0] = 0;
        XFiles.doneParsingLandmark = 1;
    }
}

void SetTimeStampString(const char *text) {
    if (text) {
        strncpy(XFiles.timestamp, text, 63);
        XFiles.timestamp[63] = 0;
        if (strcmp(text, " ") == 0) {
            XFiles.timestamp[0] = 0;
            XFiles.doneParsingTimestamp = 1;
            XFiles.doneFading = 1;
            XFiles.doneShowing = 1;
        }
    } else {
        XFiles.timestamp[0] = 0;
        XFiles.doneParsingTimestamp = 1;
        XFiles.doneFading = 1;
        XFiles.doneShowing = 1;
    }
}

void UpdateXFilesText(float elapsed) {
    if (!XFiles.doneShowing) {
        if (XFiles.displayLandmark)
            DisplayLandmarkStamp(elapsed);
        if (XFiles.displayTimestamp)
            DisplayTimeStamp(elapsed);
        if (XFiles.doneParsingTimestamp && !XFiles.doneFading)
            FadeTheXFilesText(elapsed);
    }
}

static inline void SetAlias(SoundAliasEvent &event, const char *name) { event.alias = GetStringCRC(name); }

void DisplayLandmarkStamp(float dt) {
    static float frame = 0.0f;
    float x = 40.0f;
    float y = 296.0f * CScreen::m_sHeightScale;
    if (g_bCoopMultiplayer && (g_GameSettings.profile->field_32074 & 0x10000000)) {
        x += -10.0f;
        y += -20.0f;
    }
    if (!XFiles.landmark[0]) {
        XFiles.displayTimestamp = 1;
        XFiles.doneParsingLandmark = 1;
        return;
    }
    timestampFont->DrawText(x, y, XFiles.landmarkDisplayText);
    if (!XFiles.doneParsingLandmark) {
        if (!(frame <= 0.028f)) {
            int length = strlen(XFiles.landmark);
            if (XFiles.landmarkMarker > length) {
                XFiles.landmarkMarker = length;
                XFiles.displayTimestamp = 1;
                XFiles.doneParsingLandmark = 1;
            }
            memcpy(XFiles.landmarkDisplayText, XFiles.landmark, XFiles.landmarkMarker);
            frame = 0.0f;
            ++XFiles.landmarkMarker;
            if ((unsigned int)XFiles.timestampMarker % 2 == 0) {
                SoundAliasEvent event;
                SetAlias(event, "Typewriter");
                event.SendEvent();
            }
        } else {
            frame += 0.016683351f * dt;
        }
    }
}

void DisplayTimeStamp(float dt) {
    static float frame = 0.0f;
    float x = 40.0f;
    float y = 316.0f * CScreen::m_sHeightScale;
    if (g_bCoopMultiplayer && (g_GameSettings.profile->field_32074 & 0x10000000)) {
        x += -10.0f;
        y += -20.0f;
    }
    if (!XFiles.timestamp[0]) {
        XFiles.doneParsingTimestamp = 1;
        return;
    }
    timestampFont->DrawText(x, y, XFiles.timestampDisplayText);
    if (!XFiles.doneParsingTimestamp) {
        if (!(frame <= 0.028f)) {
            int length = strlen(XFiles.timestamp);
            if (XFiles.timestampMarker > length) {
                XFiles.timestampMarker = length;
                XFiles.doneParsingTimestamp = 1;
            }
            memcpy(XFiles.timestampDisplayText, XFiles.timestamp, XFiles.timestampMarker);
            frame = 0.0f;
            ++XFiles.timestampMarker;
            if ((unsigned int)XFiles.timestampMarker % 2 == 0) {
                SoundAliasEvent event;
                SetAlias(event, "Typewriter");
                event.SendEvent();
            }
        } else {
            frame += 0.016683351f * dt;
        }
    }
}

void FadeTheXFilesText(float elapsed) {
    XFiles.alpha -= elapsed * 0.350350380f;
    if (!(XFiles.alpha >= 0.0f)) {
        XFiles.doneFading = 1;
        XFiles.doneShowing = 1;
    }
    timestampFont->SetColor(CColor(0x80, 0x80, 0x80, (int)XFiles.alpha));
    if (XFiles.alpha == 0.0f) {
        XFiles.alpha = 128.0f;
        XFiles.doneFading = 0;
        XFiles.doneShowing = 0;
    }
}

void CHeadsUpDisplay::AddHitDirection(unsigned int direction) {
    ChangeHitStatus(direction);
}

void CHeadsUpDisplay::DrawViewportEdge() {
    if (g_NumPlayers != 1 && player->GetPlayerIndex() == 0) {
        float width = (float)CScreen::m_sWidth;
        float height = (float)CScreen::m_sHeight;
        if (g_NumPlayers == 2) {
            DrawSprite(0.0f, height * 0.5f - 1.0f, width, 2.0f, *blackSprite, CColor(128, 128, 128, 128), false, 0.0f);
        } else {
            DrawSprite(0.0f, height * 0.5f - 1.0f, width, 2.0f, *blackSprite, CColor(128, 128, 128, 128), false, 0.0f);
            DrawSprite(width * 0.5f - 1.0f, 0.0f, 2.0f, height, *blackSprite, CColor(128, 128, 128, 128), false, 0.0f);
        }
    }
}

void CHeadsUpDisplay::DrawTargetName(float elapsed) {
    if (!(targetTime <= 0.0f)) {
        float alpha;
        if (!(targetTime >= 0.5f))
            alpha = (targetTime + targetTime) * 255.0f;
        else
            alpha = 255.0f;
        CFont *font = bulletText;
        CColor old = font->GetColor();
        float x, y, width, height, sx, sy;
        font->SetColor(CColor(192, 192, 192, (int)alpha));
        FONT_getrecta(font->handle, (const unsigned char *)targetName, &x, &y, &width, &height);
        font->GetScale(sx, sy);
        float scale = g_NumPlayers > 2 ? 0.5f : 0.75f;
        font->SetScale(scale, scale);
        float posX = (int)(g_viewport.left + g_viewport.width * 0.5f);
        float top = g_viewport.top;
        float viewHeight = g_viewport.height;
        float posY = (int)(top + viewHeight * 0.5f - scale * 24.0f);
        font->SetColor(CColor(192, 192, 192, (int)alpha));
        font->SetScale(scale, scale);
        int justification = font->GetJustification();
        font->SetJustification(6);
        font->DrawText(posX, posY, targetName);
        font->SetJustification(justification);
        targetTime -= elapsed * 0.0166833512f;
        font->SetScale(sx, sy);
        font->SetColor(old);
    }
}

void CHeadsUpDisplay::SetTarget(const char *name) {
    if (strlen(name) <= 10) {
        strcpy(targetName, name);
    } else {
        strncpy(targetName, name, 10);
        targetName[10] = 0;
    }
    targetTime = 1.0f;
}

void ChangeLetterboxWidth(float amount) {
    LetterBoxVerts[2].y -= amount;
    LetterBoxVerts[3].y -= amount;
    LetterBoxVerts[4].y += amount;
    LetterBoxVerts[5].y += amount;
}

// Declared inline and defined after its callers: the original has one copy, among the inline functions.
inline void CHeadsUpDisplay::DrawSprite(float x, float y, float width, float height,
                                 CSprite &sprite, CColor color, bool centered, float angle) {
    if (centered)
        memcpy(TempVerts, standardCenteredVerts, sizeof(standardCenteredVerts));
    else
        memcpy(TempVerts, standardTopLeftVerts, sizeof(standardTopLeftVerts));

    _spritepolyvert *vertex = TempVerts;
    for (int i = 0; i < 4; ++i, ++vertex) {
        vertex->color.r = color.r;
        vertex->color.g = color.g;
        vertex->color.b = color.b;
        vertex->color.a = color.a;
    }

    if (!centered) {
        TempVerts[2].x = width;
        TempVerts[1].x = width;
        TempVerts[3].y = height;
        TempVerts[2].y = height;
    } else {
        for (int i = 0; i < 4; ++i) {
            TempVerts[i].x *= width;
            TempVerts[i].y *= height;
        }
    }

    if (angle != 0.0f) {
        for (int i = 0; i < 4; ++i)
            MathFunRotateAboutY(&TempVerts[i].x, &TempVerts[i].y, angle);
    }

    for (int i = 0; i < 4; ++i) {
        TempVerts[i].x += x;
        TempVerts[i].y += y;
    }
    sprite.DrawPoly(TempVerts, 4, CSprite::Polygon);
}
