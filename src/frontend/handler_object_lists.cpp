// AI-assisted GR8E69 reconstruction; see docs/research/frontend-screens.md.
#include "FEngObjects.h"
#include <stdio.h>

// Both script names are shared with SetGroupShowOnly in packageHandler.cpp.
static const struct { char name[8]; } show __attribute__((section(".rodata.show"))) = {"Show"};
static const struct { char name[8]; } hide __attribute__((section(".rodata.hide"))) = {"Hide"};
extern "C" int strcasecmp(const char *, const char *);

int PackageHandler::SetNextObjectListIndex(char *prefix) {
    char name[64];
    int i;
    for (i = 1; ; ++i) {
        sprintf(name, "%s%d", prefix, i);
        FEObject *object = package->FindObjectByName(name);
        if (object && object->currentScript && !strcasecmp(object->currentScript->name, show.name)) {
            SetScript(package, name, hide.name);
            break;
        }
    }
    sprintf(name, "%s%d", prefix, i + 1);
    if (SetScript(package, name, show.name)) {
        sprintf(name, "%s%d", prefix, 1);
        SetScript(package, name, show.name);
    }
    return 0;
}

int PackageHandler::SetPrevObjectListIndex(char *prefix) {
    char name[64];
    int i;
    for (i = 1; ; ++i) {
        sprintf(name, "%s%d", prefix, i);
        FEObject *object = package->FindObjectByName(name);
        if (object && object->currentScript && !strcasecmp(object->currentScript->name, show.name)) {
            SetScript(package, name, hide.name);
            break;
        }
    }
    sprintf(name, "%s%d", prefix, i - 1);
    if (SetScript(package, name, show.name)) {
        i = 1;
        do {
            sprintf(name, "%s%d", prefix, i);
            if (!package->FindObjectByName(name)) break;
            ++i;
        } while (true);
        sprintf(name, "%s%d", prefix, i - 1);
        SetScript(package, name, show.name);
    }
    return 0;
}
