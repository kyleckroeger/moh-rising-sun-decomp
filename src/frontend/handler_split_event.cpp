// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#ifdef DECOMP_COMPARE
#include "PackageHandlers.h"
#include "GameSettings.h"
#include "Shell.h"
#include "MemoryCardDevice.h"
#include "handlers/MPMenuSetup.h"

struct CloseLabel { char name[20]; };
static const CloseLabel closeLabel __attribute__((section(".rodata.close"))) = {"Split Screen Close"};

// Controller ports are paired at +0x32033 and +0x32034 with a 20-byte stride.
// This view crosses the boundary between two of the slots used by the settings screen.
struct ControllerPorts {
    unsigned char primary;
    unsigned char secondary;
    unsigned char unknown02[18];
};
static inline ControllerPorts *Ports() {
    return (ControllerPorts *)&g_GameSettings.profile->players[0].data.unknown_e[1];
}

int HandlerSplitScreen::HandleEvent(unsigned int event, FEObject *, unsigned long) {
    if (event == FEHashUpper("Split Screen Continue")) {
        int joined = g_Shell.coopJoinBits;
        int names = shell->unknown_18a2[0];
        int loads = shell->unknown_18a2[2];
        int count = 0;
        int pad;
        for (pad = 0; pad < 4; ++pad) {
            int bit = 1 << pad;
            if (names & bit) {
                shell->unknown_18a2[0] &= ~(names & bit);
                pendingPlayerMask = bit;
                engine->QueuePackagePush("MPProfileNameEntry.fng", package, names & bit);
                break;
            }
        }
        if (pad > 3) {
            int failed = 0;
            if (g_Shell.inMultiplayer) {
                int player = 0;
                for (int i = 0; i < 4; ++i) {
                    int bit = 1 << i;
                    if (joined & bit) {
                        if (loads & bit) {
                            shell->unknown_18a2[2] &= ~(loads & bit);
                            SPlayerProfile *profile = g_GameSettings.GetProfile(player);
                            if (!g_hMemoryCard->Load(profile->name, profile->device, *profile)) failed |= bit;
                        }
                        ++player;
                    }
                }
            } else {
                for (int i = 0; i < 4; ++i) {
                    int bit = 1 << i;
                    if (loads & bit) {
                        unsigned char mask = loads & bit;
                        shell->unknown_18a2[2] &= ~mask;
                        SPlayerProfile *profile = g_GameSettings.GetProfile(!shell->IsCoopOnTop(mask));
                        if (!g_hMemoryCard->Load(profile->name, profile->device, *profile)) failed |= bit;
                    }
                }
            }
            if (failed) {
                int active = shell->coopJoinBits;
                for (int i = 0; i < 4; ++i) {
                    int bit = 1 << i;
                    if (active & bit) {
                        if ((failed >> i) & 1) {
                            shell->mpPlayerCount &= ~(unsigned char)bit;
                            engine->QueuePackagePush("MPSelectProfile.fng", package, bit);
                        } else {
                            shell->mpPlayerCount |= bit;
                            engine->QueuePackagePush("MPWaiting.fng", package, bit);
                        }
                    }
                }
            }
            if (pad > 3 && !failed) {
                unsigned int active = shell->mpPlayerCount;
                engine->QueueMessage(FEHashUpper("Split Screen Close Me"), 0, 0, (FEObject *)-2, 0);
                for (int i = 0; i < 4; ++i) count += (active >> i) & 1;
                g_GameSettings.profile->unknown_3201c[0] = count;
                g_GameSettings.profile->players[0].unknown_2[0] = 0;
                for (int i = 0; i < 8; ++i) {
                    if (active & (1 << i)) {
                        Slots()[i].human = 1;
                        Slots()[i].skin = 0;
                        Players()[i].skin = 0;
                        Players()[i].team = 0;
                    } else {
                        Slots()[i].human = 0;
                        Slots()[i].skin = -1;
                    }
                }
                if (!shell->unknown_18a2[0] && !shell->unknown_18a2[1]) {
                    package->controlMask = g_Shell.coopJoinBits;
                    GotoNextScreen();
                }
                if (g_Shell.inMultiplayer) {
                    int player = 0;
                    for (int i = 0; i < 4; ++i) {
                        if ((g_Shell.coopJoinBits >> i) & 1) {
                            unsigned char port = g_inputMgr.GetPortNum(i);
                            Ports()[player].primary = port;
                            Ports()[player].secondary = port;
                            ++player;
                        }
                    }
                } else {
                    for (int i = 0; i < 4; ++i) {
                        if ((g_Shell.coopJoinBits >> i) & 1) {
                            Ports()[i].primary = g_inputMgr.GetPortNum(i);
                            Ports()[i].secondary = g_inputMgr.GetPortNum(i);
                        }
                    }
                }
            }
        }
    } else if (event == FEHashUpper("Split Screen Init")) {
        int joined = shell->coopJoinBits;
        for (int i = 0; i < 4; ++i) {
            int bit = 1 << i;
            if (joined & bit) {
                if (pendingPlayerMask & bit) {
                    shell->mpPlayerCount &= ~(unsigned char)bit;
                    engine->QueuePackagePush("MPSelectProfile.fng", package, bit);
                } else {
                    shell->mpPlayerCount |= bit;
                    engine->QueuePackagePush("MPWaiting.fng", package, bit);
                }
            }
        }
    } else if (event == FEHashUpper("All Players Joined")) {
        if (!g_Shell.inCoop || g_Shell.GetNumCoopPlayers() > 2 || g_Shell.GetNumCoopPlayers() == 2) {
            unsigned int joined = shell->coopJoinBits;
            int count = 0;
            shell->mpPlayerCount |= 15;
            engine->QueueMessage(FEHashUpper(closeLabel.name), 0, 0, (FEObject *)-2, 0);
            HandlerMPProfile::m_lastProfile = 0;
            for (int i = 0; i < 4; ++i) {
                int bit = 1 << i;
                if (joined & bit) engine->QueuePackagePush("MPSelectProfile.fng", package, bit);
                count += (joined >> i) & 1;
            }
            ClearPlayerBits(shell->mpPlayerCount);
            g_inputMgr.controllerChecksEnabled = 0;
            g_Shell.unknown_3bc8 = 1;
            g_Shell.SetActiveControllerIndicies();
            g_Shell.RemoveMPViewPorts();
            g_GameSettings.profile->unknown_3201c[0] = count;
            package->controlMask = 255;
        }
    }
    return 0;
}
#endif
