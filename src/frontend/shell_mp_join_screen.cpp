// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "ShellManager.h"
#include "Shell.h"

// Retain the complete shared string pool from shell_dompcontrollerchecks.
struct JoinPackages {
    char join[12];
    char waiting[20];
};
static const JoinPackages joinPackages __attribute__((section(".rodata.join"))) =
    {"MPJoin.fng", "MPWaitingJoin.fng"};

void ShellManager::DoMPJoinScreenUpdate() {
    if (!inMultiplayer || unknown_3bc8)
        return;
    FEPackageList *list = (FEPackageList *)&engine->packages;
    if (!list)
        return;
    FEPackage *split = (FEPackage *)((FEList *)list)->FindNode("4WaySplit.fng");
    if (!split)
        return;
    int ports = (unsigned char)g_inputMgr.GetNumPorts();
    for (int i = 0; i < ports; ++i) {
        if (g_inputMgr.IsActive(i)) {
            if (!list->FindPackage(i)) {
                int device = g_inputMgr.FindDeviceIDFromPortNum(i);
                engine->QueuePackagePush(joinPackages.join, split, 1 << device);
                ++joinScreens;
            }
        } else {
            FEPackage *package = list->FindPackage(i);
            if (package) {
                engine->QueuePackagePop(package);
                --joinScreens;
            }
        }
    }
}
