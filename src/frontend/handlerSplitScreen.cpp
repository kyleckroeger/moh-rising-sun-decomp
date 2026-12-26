// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#include "FEString.h"
#include "FEGroup.h"
#include "profile.h"
#include <map>
#include "FESimpleImage.h"
#include "PackageHandlers.h"
#include "GameSettings.h"
#include "Shell.h"
#include "MemoryCardDevice.h"
#include "handlers/MPMenuSetup.h"

HandlerSplitScreen::~HandlerSplitScreen() {
    engine->QueueMessage(FEHashUpper("Split Screen Close"), 0, 0, (FEObject *)-2, 0);
}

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

void HandlerSplitScreen::GotoNextScreen() {
    engine->QueuePackageSwitch("MPGameOptions.fng", package);
}

// One player's view of the multiplayer block, stepped in 20-byte strides from its start: the player's own
// fields begin after eight bytes. SMPPlayerSlot splits the block four bytes earlier, which puts the two
// controller ports in different slots. Names inferred.
struct PlayerBlock {
    unsigned char options[8];
    unsigned char team;
    unsigned char skin;
    unsigned char unknown_0a[13];
    unsigned char primaryPort;
    unsigned char secondaryPort;
    PlayerBlock *At(int i) { return (PlayerBlock *)((MenuPlayer *)this + i); }
    void SetPrimaryPort(int i, unsigned char port) { At(i)->primaryPort = port; }
    void SetSecondaryPort(int i, unsigned char port) { At(i)->secondaryPort = port; }
};
static inline PlayerBlock *Blocks() { return (PlayerBlock *)g_GameSettings.profile->unknown_3201c; }
static inline PlayerBlock &Player(int i) { return *(PlayerBlock *)&Players()[i]; }

int HandlerSplitScreen::HandleEvent(unsigned int event, FEObject *, unsigned long) {
    int i;
    unsigned int bits;
    if (event == FEHashUpper("Split Screen Continue")) {
        int joined = g_Shell.coopJoinBits;
        int names = shell->unknown_18a2[0];
        int loads = shell->unknown_18a2[2];
        int pad = 0;
        int count = 0;
        for (; pad < 4; ++pad) {
            int bit = 1 << pad;
            if (!(names & bit)) continue;
            shell->unknown_18a2[0] &= ~(names & bit);
            pendingPlayerMask = bit;
            engine->QueuePackagePush("MPProfileNameEntry.fng", package, names & bit);
            break;
        }
        if (pad > 3) {
            int failed;
            if (g_Shell.inMultiplayer) {
                int player = 0;
                failed = 0;
                for (i = 0; i < 4; ++i) {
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
                failed = 0;
                for (i = 0; i < 4; ++i) {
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
                for (i = 0; i < 4; ++i) {
                    int bit = 1 << i;
                    if (active & bit) {
                        if ((failed >> i) & 1) {
                            unsigned char mask = bit;
                            shell->mpPlayerCount &= ~mask;
                            engine->QueuePackagePush("MPSelectProfile.fng", package, bit);
                        } else {
                            shell->mpPlayerCount |= bit;
                            engine->QueuePackagePush("MPWaiting.fng", package, bit);
                        }
                    }
                }
            }
            if (pad > 3 && !failed) {
                int active = shell->mpPlayerCount;
                bits = active;
                engine->QueueMessage(FEHashUpper("Split Screen Close Me"), 0, 0, (FEObject *)-2, 0);
                for (i = 0; i < 4; ++i) count += (bits >> i) & 1;
                g_GameSettings.profile->unknown_3201c[0] = count;
                g_GameSettings.profile->players[0].unknown_2[0] = 0;
                for (i = 0; i < 8; ++i) {
                    int bit = 1 << i;
                    if (active & bit) {
                        Slots()[i].human = 1;
                        Slots()[i].skin = 0;
                        Player(i).skin = 0;
                        Player(i).team = 0;
                    } else {
                        Slots()[i].human = 0;
                        Slots()[i].skin = -1;
                    }
                }
                if (!shell->unknown_18a2[0]) {
                    if (!shell->unknown_18a2[1]) {
                        package->controlMask = g_Shell.coopJoinBits;
                        GotoNextScreen();
                    }
                }
                if (g_Shell.inMultiplayer) {
                    int player = 0;
                    for (i = 0; i < 4; ++i) {
                        if ((g_Shell.coopJoinBits >> i) & 1) {
                            unsigned char port = g_inputMgr.GetPortNum(i);
                            Player(player).primaryPort = port;
                            Player(player).secondaryPort = port;
                            ++player;
                        }
                    }
                } else {
                    CDeviceManager &inputs = g_inputMgr;
                    for (i = 0; i < 4; ++i) {
                        if ((g_Shell.coopJoinBits >> i) & 1) {
                            Blocks()->SetPrimaryPort(i, inputs.GetPortNum(i));
                            Blocks()->SetSecondaryPort(i, inputs.GetPortNum(i));
                        }
                    }
                }
            }
        }
    } else if (event == FEHashUpper("Split Screen Init")) {
        int joined = shell->coopJoinBits;
        for (i = 0; i < 4; ++i) {
            int bit = 1 << i;
            if (joined & bit) {
                if (pendingPlayerMask & bit) {
                    unsigned char mask = bit;
                    shell->mpPlayerCount &= ~mask;
                    engine->QueuePackagePush("MPSelectProfile.fng", package, bit);
                } else {
                    shell->mpPlayerCount |= bit;
                    engine->QueuePackagePush("MPWaiting.fng", package, bit);
                }
            }
        }
    } else if (event == FEHashUpper("All Players Joined")) {
        if (!g_Shell.inCoop || g_Shell.GetNumCoopPlayers() > 2 || g_Shell.GetNumCoopPlayers() == 2) {
            int joined = shell->coopJoinBits;
            bits = joined;
            int count;
            shell->mpPlayerCount |= 15;
            engine->QueueMessage(FEHashUpper("Split Screen Close"), 0, 0, (FEObject *)-2, 0);
            HandlerMPProfile::m_lastProfile = 0;
            count = 0;
            for (i = 0; i < 4; ++i) {
                int bit = 1 << i;
                if (bit & joined) engine->QueuePackagePush("MPSelectProfile.fng", package, bit);
                count += (bits >> i) & 1;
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
