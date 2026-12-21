// AI-assisted GR8E69 reconstruction. See docs/research/frontend-shell-state.md.
#ifdef DECOMP_COMPARE
#include "ShellManager.h"
#include "Shell.h"
#include "JoinPackages.h"

extern unsigned long waitingHash asm("szMPWaitingNameHash.8868");
extern int waitingHashGuard asm("_.tmp_6.8869");
static const char unjoin[20] __attribute__((section(".rodata.unjoin"))) = "Feng Player Unjoin";

void ShellManager::DoCoopJoinScreenUpdate() {
    if (!inCoop || unknown_3bc8)
        return;
    FEList *list = &engine->packages;
    if (!list || !list->FindNode(joinPackages.coop))
        return;
    for (int i = 0; i < 2; ++i) {
        if (!coopJoin[i].package || coopJoin[i].port == -1 || g_inputMgr.IsActive(coopJoin[i].port))
            continue;
        if (!waitingHashGuard) {
            waitingHash = FEHashUpper(joinPackages.waiting);
            waitingHashGuard = 1;
        }
        unsigned long hash = waitingHash;
        for (FEPackage *p = (FEPackage *)list->head; p; p = (FEPackage *)p->next) {
            if (p->hash == hash && p->groupId == coopJoin[i].port) {
                DoCoopUnjoin(p, p->groupId);
                engine->QueueMessage(FEHashUpper(unjoin), 0, p, (FEObject *)-3, 0);
            }
        }
    }
}
#endif
