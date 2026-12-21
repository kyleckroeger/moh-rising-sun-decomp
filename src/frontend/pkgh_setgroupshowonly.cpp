// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#include "FEngObjects.h"
#include "GameSettings.h"
#include <stdio.h>
extern "C" int strcasecmp(const char *, const char *);
void DebugMsg(const char *, ...);

extern unsigned long sSHOW asm("sSHOW.3658");
extern int sSHOWGuard asm("_.tmp_23.3659");
extern unsigned long sHIDE asm("sHIDE.3660");
extern int sHIDEGuard asm("_.tmp_24.3661");

struct GroupLabel { char name[8]; };
static const GroupLabel show __attribute__((section(".rodata.show"))) = {"Show"};
static const GroupLabel hide __attribute__((section(".rodata.hide"))) = {"Hide"};

int PackageHandler::SetGroupShowOnly(FEGroup *group, unsigned long hash) {
    if (!sSHOWGuard) {
        sSHOW = FEHashUpper(show.name);
        sSHOWGuard = 1;
    }
    if (!sHIDEGuard) {
        sHIDE = FEHashUpper(hide.name);
        sHIDEGuard = 1;
    }
    for (FEObject *child = (FEObject *)group->childList.head; child; child = (FEObject *)child->next) {
        if (child->hash == hash) child->SetScript(sSHOW, false);
        else child->SetScript(sHIDE, false);
    }
    return 0;
}

int PackageHandler::SetGroupShowOnly(FEGroup *group, const char *name) { return SetGroupShowOnly(group, FEHashUpper(name)); }
int PackageHandler::SetGroupShowOnly(unsigned long groupHash, unsigned long hash) {
    FEGroup *group = (FEGroup *)package->FindObjectByHash(groupHash);
    int result;
    if (group) result = SetGroupShowOnly(group, hash);
    else result = -3;
    return result;
}
void PackageHandler::QueueMessage(unsigned int message) { engine->QueueMessage(message, 0, package, (FEObject *)0xfffffffd, 0); }
void PackageHandler::HandleTick() {}
