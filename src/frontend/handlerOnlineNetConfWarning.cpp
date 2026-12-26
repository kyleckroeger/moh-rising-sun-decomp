// AI-assisted GR8E69 reconstruction. See docs/research/frontend-online-menus.md.
#include "FEString.h"
#include "FESimpleImage.h"
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "CRC.h"
#include "PackageHandlers.h"
#include "GameSettingsViews.h"


int HandlerOnlineNetConfWarning::HandleEvent(unsigned int event, FEObject *, unsigned long) {
    static unsigned long sLAUNCH_NET_CONFIG_UTILITY = FEHashUpper("Launch Net Config Utility");
    static unsigned long sLAUNCH_ONLINE = FEHashUpper("Launch Online");
    if (event == sLAUNCH_NET_CONFIG_UTILITY) {
        LaunchNetConfigUtility();
    } else if (event == sLAUNCH_ONLINE) {
        g_GameFlow.startingMP = 1;
        g_GameSettings.SetNextMissionAndLevel(4, 1, 0);
        MPSetup()->flags &= ~0x40000000;
        g_GameSettings.profile->mpSetup.playerCount = 1;
    }
    return 0;
}

void HandlerOnlineNetConfWarning::LaunchNetConfigUtility() {}
