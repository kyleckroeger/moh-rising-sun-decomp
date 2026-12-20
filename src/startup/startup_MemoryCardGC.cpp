// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "StartupStorage.h"
#include "RealmcDriver.h"

extern Realmc::IconInfo g_sIconDataInfo;
extern Realmc::BannerInfo g_sBannerDataInfo;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        g_sIconDataInfo.count = 0;
        g_sIconDataInfo.data = 0;
        g_sBannerDataInfo.data = 0;
    }
}
