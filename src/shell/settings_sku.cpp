// AI-assisted GR8E69 reconstruction. See docs/research/frontend-profile-reset.md.
#include "GameSettingsViews.h"

void DebugMsg(const char *, ...);
extern "C" int strcasecmp(const char *, const char *);
static const char gameSection[8] __attribute__((section(".rodata.game"))) = "game";

void CGameSettings::SetSkuType(CConfigFile &config) {
    char sku[40];
    const char *section = gameSection;
    config.SetSection(section);
    config.AsString("sku", sku, sizeof(sku));
    if (!strcasecmp(sku, "us")) skuType = 0;
    else if (!strcasecmp(sku, "multi")) skuType = 1;
    else if (!strcasecmp(sku, "fre")) skuType = 2;
    else if (!strcasecmp(sku, "ger")) skuType = 3;
    else if (!strcasecmp(sku, "spa")) skuType = 4;
    else if (!strcasecmp(sku, "kr")) skuType = 5;
    else if (!strcasecmp(sku, "tw")) skuType = 6;
    else if (!strcasecmp(sku, "jp")) skuType = 7;
    else {
        skuType = 0;
        DebugMsg("Invalid SKU in game.cfg!\n");
    }
}
