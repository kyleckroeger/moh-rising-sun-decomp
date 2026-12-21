// AI-assisted GR8E69 reconstruction. See docs/Memory.md.
#include "GameSettings.h"
#include "MemoryCardGC.h"

extern "C" void *MEM_allocalign(const char *, int, int, int, int);
extern "C" void MEM_clear(void *, unsigned int);
extern Realmc::ConfigSettings settings asm("settings.3237");
extern int settingsGuard asm("_.tmp_0.3238");
extern char g_sIconData[2048], g_sBannerData[6144];
extern Realmc::IconInfo g_sIconDataInfo;
extern Realmc::BannerInfo g_sBannerDataInfo;

static inline void ClearFile(CardFileInfoView &file) {
    file.prefix.name = 0;
    file.prefix.size = 0;
    *(const unsigned short **)file.prefix.unknown_08 = 0;
    file.prefix.title = 0;
    file.prefix.titleLength = 0;
    file.prefix.comment = 0;
    file.prefix.commentLength = 0;
    file.prefix.icon = 0;
    file.prefix.banner = 0;
    file.unknown24 = 0;
    file.unknown28 = 0;
    file.unknown2c = 0;
}

CMemoryCardGC::CMemoryCardGC() {
    CardStartInfoView *start = &startInfo;
    ClearFile(start->file);
    Realmc::CardID *card = &startInfo.card;
    card->slot = 0;
    card->type = 0;
    start->blockCount = 0;
    start->unknown3c = 0;
    start->requiredFiles = 0;
    start->requiredBlocks = 0;
    start->unknown48 = 0;
    start->unknown38 = 0;
    ClearFile(fileInfo);
    saveSuccess = 0;
    loadSuccess = 0;
    operationActive = 0;
    scanTask = 0;
    scanDevice = 0;
    defaultReply = 1;
    g_pMCInstance = this;
    if (!settingsGuard) {
        settings.memAlloc = 0;
        settings.memFree = 0;
        settings.sizeAlloc = 0;
        settings.sizeFree = 0;
        settingsGuard = 1;
    }
    MEM_clear(&settings, sizeof(settings));
    settings.memAlloc = MEM_allocalign;
    settings.memFree = Free;
    interface = (CardInterfaceView *)Realmc::Interface::CreateInstance(settings);
    CMCDevice::Init((Realmc::Interface *)interface);
    interface->SetTrcMessageFile(GetTextDatabase());

    g_sIconDataInfo.count = 1;
    g_sIconDataInfo.data = g_sIconData;
    g_sIconDataInfo.compact = 0;
    g_sBannerDataInfo.data = g_sBannerData;
    g_sBannerDataInfo.wide = 0;
    switch (g_GameSettings.skuType) {
    case 2: GAME_CODE = "GR8F"; break;
    case 0: GAME_CODE = "GR8E"; break;
    case 3: GAME_CODE = "GR8D"; break;
    case 1: GAME_CODE = "GR8P"; break;
    case 5: GAME_CODE = "GR8E"; break;
    case 7: GAME_CODE = "GR8E"; break;
    default: GAME_CODE = "GR8E"; break;
    }
}
