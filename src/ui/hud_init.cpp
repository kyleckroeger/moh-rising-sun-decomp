// AI-assisted reconstruction from GR8E69. See docs/research/hud-drawing.md.
#include "HudDrawing.h"
#include "Toilet.h"
#include "GameSettings.h"

extern "C" void *DWI_alloc(const char *, int, int);
inline void *operator new(unsigned int size, const char *label) { return DWI_alloc(label, size, 1024); }

extern CFont *timestampFont;
extern int bReady;
extern CSprite *g_pAlliedIcon, *g_pJapaneseIcon, *g_pSmallAlliedIcon, *g_pSmallJapaneseIcon;
void InitTimeStampStuff();
void ResetTimeStampStuff();

// These default paths precede the constructor's constant pool in HeadsUpDisplay.cpp.
static const char dialPath[] __attribute__((section(".rodata.hud_paths"), aligned(4))) = { 'd', 'a', 't', 'a', '\\', 'c', 'o', 'm', 'p', 'a', 's', 's', 'D', 'i', 'a', 'l', '.', 'g', 's', 'h', 0 };
static const char edgePath[] __attribute__((section(".rodata.hud_paths"), aligned(4))) = { 'd', 'a', 't', 'a', '\\', 'c', 'o', 'm', 'p', 'a', 's', 's', 'E', 'd', 'g', 'e', '.', 'g', 's', 'h', 0 };
static const char healthPath[] __attribute__((section(".rodata.hud_paths"), aligned(4))) = { 'd', 'a', 't', 'a', '\\', 'h', 'e', 'a', 'l', 't', 'h', 'M', 'e', 't', 'e', 'r', '.', 'g', 's', 'h', 0 };
static const char hitPath[] __attribute__((section(".rodata.hud_paths"), aligned(4))) = { 'd', 'a', 't', 'a', '\\', 'h', 'i', 't', 'M', 'e', 't', 'e', 'r', '.', 'g', 's', 'h', 0 };
static const char blackPath[] __attribute__((section(".rodata.hud_paths"), aligned(4))) = { 'd', 'a', 't', 'a', '\\', 'b', 'l', 'a', 'c', 'k', 'S', 'p', 'r', 'i', 't', 'e', '.', 'g', 's', 'h', 0 };

void CHeadsUpDisplay::Init() {
    compassScale = 1.0f;
    timerScale = ammoScale = 1.0f;
    if (g_bInMultiplayerMode) {
        if (!circleSprite)
            circleSprite = new ("source/UserInterface/HeadsUpDisplay.cpp:545") CSprite("data\\blackCircle.gsh", CSprite::LoadAlternate);
        if (!bReady) {
            bReady = 1;
            g_pAlliedIcon = new ("source/UserInterface/HeadsUpDisplay.cpp:553") CSprite("data\\IconAllied.gsh", CSprite::LoadAlternate);
            g_pJapaneseIcon = new ("source/UserInterface/HeadsUpDisplay.cpp:554") CSprite("data\\IconJap.gsh", CSprite::LoadAlternate);
            g_pAlliedIcon->field1c = 0;
            g_pAlliedIcon->field20 = 0;
            g_pJapaneseIcon->field1c = 0;
            g_pJapaneseIcon->field20 = 0;
            g_pSmallAlliedIcon = new ("source/UserInterface/HeadsUpDisplay.cpp:558") CSprite("data\\smallAlliedFlag.gsh", CSprite::LoadAlternate);
            g_pSmallJapaneseIcon = new ("source/UserInterface/HeadsUpDisplay.cpp:559") CSprite("data\\smallAxisFlag.gsh", CSprite::LoadAlternate);
        }
        if (g_NumPlayers > 2) {
            compassScale = 0.56f;
            timerScale = ammoScale = 0.65f;
        } else if (g_NumPlayers == 2) {
            compassScale = 0.8f;
            timerScale = ammoScale = 0.9f;
        }
    }
    const char *dial = dialPath;
    LevelFileContentsStruct_ *level = TLT_FindNextResourceByType((TLTResourceID)27, 0);
    if (level)
        dial = (const char *)level->data[99]->value;
    if (!compassSprite) {
        if (dial)
            compassSprite = new ("source/UserInterface/HeadsUpDisplay.cpp:590") CSprite(dial, CSprite::LoadAlternate);
        if (!compassSprite)
            compassSprite = new ("source/UserInterface/HeadsUpDisplay.cpp:593") CSprite(dialPath, CSprite::LoadAlternate);
    }
    if (!compassEdgeSprite)
        compassEdgeSprite = new ("source/UserInterface/HeadsUpDisplay.cpp:596") CSprite(edgePath, CSprite::LoadAlternate);
    if (!healthSprite)
        healthSprite = new ("source/UserInterface/HeadsUpDisplay.cpp:602") CSprite(healthPath, CSprite::LoadAlternate);
    if (!hitMeterSprite)
        hitMeterSprite = new ("source/UserInterface/HeadsUpDisplay.cpp:605") CSprite(hitPath, CSprite::LoadAlternate);
    if (g_bInMultiplayerMode) {
        if (!dotSprite)
            dotSprite = new ("source/UserInterface/HeadsUpDisplay.cpp:633") CSprite("data\\dot.gsh", CSprite::LoadAlternate);
        if (!greySprite)
            greySprite = new ("source/UserInterface/HeadsUpDisplay.cpp:636") CSprite("data\\grey.gsh", CSprite::LoadAlternate);
        if (!starSprite)
            starSprite = new ("source/UserInterface/HeadsUpDisplay.cpp:639") CSprite("data\\star.gsh", CSprite::LoadAlternate);
    }
    if (!blackSprite)
        blackSprite = new ("source/UserInterface/HeadsUpDisplay.cpp:654") CSprite(blackPath, CSprite::LoadAlternate);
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
