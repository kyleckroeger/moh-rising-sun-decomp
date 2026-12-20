// AI-assisted GR8E69 reconstruction. See docs/Loading.md.
#include "GameSettings.h"
#include "MohLoader.h"
#include "GCPADStatus.h"
#include <dolphin/dvd.h>
#include <stdio.h>

enum GcSwapDiscsMode { SwapInitial, SwapNext };
extern DVDCommandBlock g_SwapDiskCommandBlock;
extern "C" void VIWaitForRetrace();
int CheckDiscChangeStatus();
void DiscErrorCleared();

int SwapDiscs(GcSwapDiscsMode mode) {
    MohLoaderGc *loader = MohLoaderGc::InstanceGc();
    int disc = 1 - DVDGetCurrentDiskID()->diskNumber;
    const char *game;
    switch (g_GameSettings.skuType) {
    case 2: game = "GR8F"; break;
    case 0: game = "GR8E"; break;
    case 3: game = "GR8D"; break;
    case 1: game = "GR8P"; break;
    case 5: game = "GR8E"; break;
    case 7: game = "GR8E"; break;
    default: game = "GR8E"; break;
    }
    DVDDiskID id;
    DVDGenerateDiskID(&id, game, "69", disc, 0);
    while (!DVDChangeDiskAsync(&g_SwapDiskCommandBlock, &id, 0)) {
        if (loader->IsResetConsoleRequested())
            loader->ResetConsole();
    }
    int cancelled = 0;
    int status;
    do {
        status = CheckDiscChangeStatus();
        if (loader->IsResetConsoleRequested())
            loader->ResetConsole();
        VIWaitForRetrace();
        if (mode == SwapNext) {
            for (int i = 0; i < 4 && !cancelled; ++i) {
                GCPADStatus pad = *PAD_getdataptr(i);
                if (!pad.error && (pad.buttons & 0x200)) {
                    while (!DVDCancelAsync(&g_SwapDiskCommandBlock, 0)) {
                        if (loader->IsResetConsoleRequested())
                            loader->ResetConsole();
                    }
                    DiscErrorCleared();
                    cancelled = 1;
                }
            }
        }
    } while (status && !cancelled);
    printf("END SwapDiscs\n");
    return cancelled;
}
