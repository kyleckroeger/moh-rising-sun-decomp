// AI-assisted GR8E69 reconstruction. See docs/research/frontend-online-menus.md.
#include "FEString.h"
#include "FESimpleImage.h"
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "CRC.h"
#include "PackageHandlers.h"
#include "GameSettingsViews.h"

extern unsigned long sLAUNCH_NET_CONFIG_UTILITY asm("sLAUNCH_NET_CONFIG_UTILITY.8961");
extern int sLAUNCH_NET_CONFIG_UTILITYGuard asm("_.tmp_0.8962");
extern unsigned long sLAUNCH_ONLINE asm("sLAUNCH_ONLINE.8963");
extern int sLAUNCH_ONLINEGuard asm("_.tmp_1.8964");

int HandlerOnlineNetConfWarning::HandleEvent(unsigned int event, FEObject *, unsigned long) {
    if (!sLAUNCH_NET_CONFIG_UTILITYGuard) {
        unsigned long id = FEHashUpper("Launch Net Config Utility");
        sLAUNCH_NET_CONFIG_UTILITY = id;
        sLAUNCH_NET_CONFIG_UTILITYGuard = 1;
    }
    if (!sLAUNCH_ONLINEGuard) {
        sLAUNCH_ONLINE = FEHashUpper("Launch Online");
        sLAUNCH_ONLINEGuard = 1;
    }
    if (event == sLAUNCH_NET_CONFIG_UTILITY) {
        LaunchNetConfigUtility();
    } else if (event == sLAUNCH_ONLINE) {
        g_GameFlow.startingMP = 1;
        g_GameSettings.SetNextMissionAndLevel(4, 1, 0);
        MPSetup()->flags &= ~0x40000000;
        g_GameSettings.profile->unknown_3201c[0] = 1;
    }
    return 0;
}

void HandlerOnlineNetConfWarning::LaunchNetConfigUtility() {}
