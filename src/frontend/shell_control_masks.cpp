// AI-assisted GR8E69 reconstruction; see docs/research/frontend-screens.md and docs/Frontend.md.
#include "PackageHandlers.h"
#include "ShellManager.h"
#include "Shell.h"
#include "GameSettings.h"

void ShellManager::DoPackageControlMaskUpdating() {
    FEList *list = &engine->packages;
    if (list) {
        const char *splitName = "4WaySplit.fng";
        if (list->FindNode(splitName) || list->FindNode("Coop4WaySplit.fng")) {
            static const unsigned long szMPJoinNameHash = FEHashUpper("MPJoin.fng");
            static const unsigned long szMPWaitingNameHash = FEHashUpper("MPWaitingJoin.fng");
            static const unsigned long szMPFourWaySplitNameHash = FEHashUpper(splitName);
            static const unsigned long szMPCoopFourWaySplitNameHash = FEHashUpper("Coop4WaySplit.fng");
            unsigned char ports = 15;
            coopJoinBits &= ~ports;
            for (FEPackage *p = (FEPackage *)list->head; p; p = (FEPackage *)p->next) {
                if (p->hash == szMPJoinNameHash || p->hash == szMPWaitingNameHash) {
                    int device = g_inputMgr.FindDeviceIDFromPortNum(p->groupId);
                    if (device != -1) {
                        int mask = 1 << device;
                        p->controlMask = mask;
                        if (p->hash == szMPWaitingNameHash) coopJoinBits |= mask;
                    }
                }
                if (p->hash == szMPFourWaySplitNameHash || p->hash == szMPCoopFourWaySplitNameHash) {
                    p->controlMask = 255;
                    p->groupId = -1;
                }
            }
        }
    }
}

void ShellManager::DoCoopPackageControlMaskUpdating() {
    if (GetNumCoopPlayers() != 1) return;
    FEList *list = &engine->packages;
    if (list) {
        static unsigned int szMPJoinNameHash = FEHashUpper("MPJoin.fng");
        static unsigned int szMPWaitingJoinNameHash = FEHashUpper("MPWaitingJoin.fng");
        FEPackage *waiting = 0;
        FEPackage *p;
        for (p = (FEPackage *)list->head; p; p = (FEPackage *)p->next) {
            if (p->hash != szMPWaitingJoinNameHash) continue;
            waiting = p;
            break;
        }
        if (waiting) {
            unsigned int joinHash = szMPJoinNameHash;
            for (p = (FEPackage *)list->head; p; p = (FEPackage *)p->next) {
                if (p->hash == joinHash) {
                    p->controlMask = ~(unsigned char)waiting->controlMask & 15;
                    break;
                }
            }
        }
    }
}

// Both player slots go through one setter: the unchanged one is read and written back. Name inferred.
static inline void SetProfileIndices(signed char first, signed char second) {
    g_GameSettings.profile->profileIndex[0] = first;
    g_GameSettings.profile->profileIndex[1] = second;
}

void ShellManager::DoCoopJoinInfoUpdating() {
    for (int i = 0; i < 2; ++i) {
        if (coopJoin[i].port != -1) {
            unsigned char device = g_inputMgr.FindDeviceIDFromPortNum(coopJoin[i].port);
            coopJoin[i].mask = 1 << device;
            if (i == 0) {
                SetProfileIndices(device, g_GameSettings.profile->profileIndex[1]);
            } else if (i == 1) SetProfileIndices(g_GameSettings.profile->profileIndex[0], device);
        }
    }
}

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
                engine->QueuePackagePush("MPJoin.fng", split, 1 << device);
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

void ShellManager::DoMPControllerChecks() {}
void ShellManager::RemoveMPViewPorts() {
    if (engine) {
        FEPackageList *list = (FEPackageList *)&engine->packages;
        if (list) {
            unsigned long viewport = FEHashUpper("MPJoin.fng");
            unsigned long split = FEHashUpper("MPWaitingJoin.fng");
            for (int i = 0; i < (unsigned char)g_inputMgr.GetNumPorts(); i++) {
                FEPackage *p = list->FindPackage((unsigned char)i);
                if (p && (p->hash == viewport || p->hash == split)) engine->QueuePackagePop(p);
            }
        }
    }
}
void ShellManager::ResetActiveControllerIndicies() {
    for (int i = 0; i < 4; i++) activeControllers[i] = -1;
}
void ShellManager::SetActiveControllerIndicies() {
    ResetActiveControllerIndicies();
    FEPackageList *list = (FEPackageList *)&engine->packages;
    if (list) {
        signed char count = 0;
        for (int i = 0; i <= 3; i++) {
            if ((coopJoinBits >> i) & 1) {
                FEPackage *package = list->FindPackage("MPWaitingJoin.fng", i);
                if (package) activeControllers[count++] = package->groupId;
            }
        }
    }
}

// Accessor inferred from the code around the loop; its name is not in the symbols.
static inline signed char GroupId(const FEPackage *package) { return package->groupId; }

void ShellManager::DoCoopJoinScreenUpdate() {
    if (!inCoop || unknown_3bc8)
        return;
    FEList *list = &engine->packages;
    if (!list || !list->FindNode("Coop4WaySplit.fng"))
        return;
    for (int i = 0; i < 2; ++i) {
        if (!coopJoin[i].package || coopJoin[i].port == -1 || g_inputMgr.IsActive(coopJoin[i].port))
            continue;
        static const unsigned long szMPWaitingNameHash = FEHashUpper("MPWaitingJoin.fng");
        for (FEPackage *p = (FEPackage *)list->head; p; p = (FEPackage *)p->next) {
            if (p->hash == szMPWaitingNameHash && GroupId(p) == coopJoin[i].port) {
                DoCoopUnjoin(p, GroupId(p));
                engine->QueueMessage(FEHashUpper("Feng Player Unjoin"), 0, p, (FEObject *)-3, 0);
            }
        }
    }
}

void ShellManager::DoCoopControllerChecks() {}
void ShellManager::ResetCoopJoinInfo(signed char index) {
    if (index == -1) {
        for (unsigned char i = 0; i <= 1; i++) {
            coopJoin[i].package = 0;
            coopJoin[i].port = -1;
            coopJoin[i].mask = 0;
        }
    } else {
        coopJoin[index].package = 0;
        coopJoin[index].port = -1;
        coopJoin[index].mask = 0;
    }
}

void ShellManager::ResetCoopJoinInfoFromPortNum(unsigned char port) {
    for (unsigned char i = 0; i < 2; ++i) {
        if (coopJoin[i].port == port) {
            coopJoin[i].package = 0;
            coopJoin[i].port = -1;
            coopJoin[i].mask = 0;
            break;
        }
    }
}
void ShellManager::SetCoopJoinInfo(FEPackage *package, unsigned long mask) {
    int i;
    for (i = 0; i < 2; ++i) {
        if (!coopJoin[i].package) break;
    }
    coopJoin[i].package = package;
    unsigned char device = GetDeviceIndexFromControlMask(package->controlMask);
    coopJoin[i].port = g_inputMgr.GetPortNum(device);
    if (i == 0) {
        SetProfileIndices(device, g_GameSettings.profile->profileIndex[1]);
    } else if (i == 1) SetProfileIndices(g_GameSettings.profile->profileIndex[0], device);
    coopJoin[i].mask = mask;
}

int ShellManager::IsCoopOnTop(unsigned char mask) {
    unsigned char port = GetPortNumFromControlMask(mask);
    return coopJoin[0].port == port;
}
int ShellManager::IsCoopOnTopFromPortNum(unsigned char port) { return coopJoin[0].port == port; }

// The two helpers below are inferred: a package's group setter and the ports a control mask leaves free.
static inline void SetGroupId(FEPackage *package, signed char group) { package->groupId = group; }
static inline unsigned char OtherPorts(unsigned char mask) { return ~mask & 15; }
// Inferred inline setter; the index is a parameter.
static inline void SetQuadrantUsed(ShellManager *shell, int quadrant, int used) { shell->quadrantUsed[quadrant] = used; }

void ShellManager::DoCoopUnjoin(FEPackage *current, signed char controller) {
    unsigned long mask = current->controlMask;
    unsigned char port;
    if (controller == -1)
        port = GetPortNumFromControlMask(mask);
    else
        port = controller;
    bool top;
    if (IsCoopOnTopFromPortNum(port)) {
        SetQuadrantUsed(this, 0, 0);
        top = true;
    } else {
        quadrantUsed[1] = 0;
        top = false;
    }
    ResetCoopJoinInfoFromPortNum(port);
    unsigned char unjoining = mask;
    coopJoinBits &= ~unjoining;
    int players = GetNumCoopPlayers();
    if (players == 1) {
        FEList *list = &engine->packages;
        if (list) {
            unsigned long hash = FEHashUpper("MPWaitingJoin.fng");
            for (FEPackage *other = (FEPackage *)list->head; other; other = (FEPackage *)other->next) {
                if (other->hash == hash && other != current) {
                    current->controlMask = OtherPorts(other->controlMask);
                    SetGroupId(current, -1);
                    break;
                }
            }
        }
    } else if (players == 0) {
        FEList *list = &engine->packages;
        if (!list)
            return;
        unsigned long hash = FEHashUpper("MPJoin.fng");
        FEPackage *other = (FEPackage *)list->head;
        while (other && (other->hash != hash || other == current))
            other = (FEPackage *)other->next;
        if (!other) {
            hash = FEHashUpper("MPWaitingJoin.fng");
            other = (FEPackage *)list->head;
            while (other && (other->hash != hash || other == current))
                other = (FEPackage *)other->next;
        }
        if (other) {
            if (top) {
                current->controlMask = 0xaf;
                current->groupId = -1;
                other->controlMask = 0xb0;
                other->groupId = -1;
            } else {
                current->controlMask = 0xb0;
                current->groupId = -1;
                other->controlMask = 0xaf;
                other->groupId = -1;
            }
        }
    }
}
