// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#ifdef DECOMP_COMPARE
#include "PackageHandlers.h"
#include "GameSettings.h"
#include "Shell.h"
#include "MemoryCardDevice.h"
#include "handlers/MPMenuSetup.h"

int HandlerSplitScreen::Init(const char *) {
    int cleared = 0;
    ClearPlayerBits(shell->unknown_18a2[1]);
    ClearPlayerBits(shell->coopJoinBits);
    ClearPlayerBits(shell->mpPlayerCount);
    ClearPlayerBits(shell->unknown_18a2[0]);
    g_inputMgr.controllerChecksEnabled = true;
    g_Shell.unknown_3bc8 = false;
    g_Shell.RemoveMPViewPorts();
    if (g_Shell.inCoop == 0) g_Shell.inMultiplayer = true;
    pendingPlayerMask = cleared;
    g_hMemoryCard->OnEnterInteractiveMode();
    return 0;
}
#endif
