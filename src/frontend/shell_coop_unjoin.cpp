// AI-assisted GR8E69 reconstruction. See docs/research/frontend-shell-state.md.
#ifdef DECOMP_COMPARE
#include "ShellManager.h"
#include "JoinPackages.h"

static inline FEPackage *OtherPackage(FEList *list, const char *name, FEPackage *current) {
    unsigned long hash = FEHashUpper(name);
    FEPackage *other = (FEPackage *)list->head;
    while (other && (other->hash != hash || other == current))
        other = (FEPackage *)other->next;
    return other;
}

void ShellManager::DoCoopUnjoin(FEPackage *current, signed char controller) {
    unsigned long mask = current->controlMask;
    unsigned char port;
    if (controller == -1)
        port = GetPortNumFromControlMask(mask);
    else
        port = controller;
    bool top;
    if (IsCoopOnTopFromPortNum(port)) {
        quadrantUsed[0] = 0;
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
            FEPackage *other = OtherPackage(list, joinPackages.waiting, current);
            if (other) {
                unsigned char remaining = other->controlMask;
                current->groupId = -1;
                current->controlMask = ~remaining & 15;
            }
        }
    } else if (players == 0) {
        FEList *list = &engine->packages;
        if (!list)
            return;
        FEPackage *other = OtherPackage(list, joinPackages.join, current);
        if (!other)
            other = OtherPackage(list, joinPackages.waiting, current);
        if (other) {
            if (top) {
                current->controlMask = 0xaf;
                current->groupId = -1;
                other->groupId = -1;
                other->controlMask = 0xb0;
            } else {
                current->controlMask = 0xb0;
                current->groupId = -1;
                other->groupId = -1;
                other->controlMask = 0xaf;
            }
        }
    }
}
#endif
