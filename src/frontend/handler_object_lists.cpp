// AI-assisted GR8E69 reconstruction; see docs/research/frontend-screens.md.
#ifdef DECOMP_COMPARE
#include "FEngObjects.h"
#include <stdio.h>
extern "C" int strcasecmp(const char *, const char *);
int PackageHandler::SetObjectListIndex(char *prefix, unsigned int index) {
    char name[64];
    sprintf(name, "%s%d", prefix, index);
    int i = 1;
    if (!package->FindObjectByName(name)) return -1;
    do {
        sprintf(name, "%s%d", prefix, i);
        if (SetScript(package, name, "Hide")) break;
        ++i;
    } while (true);
    sprintf(name, "%s%d", prefix, index);
    SetScript(package, name, "Show");
    return 0;
}
int PackageHandler::SetNextObjectListIndex(char *prefix) {
    char name[64];
    int i;
    for (i = 1; ; ++i) {
        sprintf(name, "%s%d", prefix, i);
        FEObject *object = package->FindObjectByName(name);
        if (object && object->currentScript && !strcasecmp(object->currentScript->name, "Show")) break;
    }
    SetScript(package, name, "Hide");
    sprintf(name, "%s%d", prefix, i + 1);
    if (SetScript(package, name, "Show")) {
        sprintf(name, "%s%d", prefix, 1);
        SetScript(package, name, "Show");
    }
    return 0;
}
int PackageHandler::SetPrevObjectListIndex(char *prefix) {
    char name[64];
    int i;
    for (i = 1; ; ++i) {
        sprintf(name, "%s%d", prefix, i);
        FEObject *object = package->FindObjectByName(name);
        if (object && object->currentScript && !strcasecmp(object->currentScript->name, "Show")) break;
    }
    SetScript(package, name, "Hide");
    sprintf(name, "%s%d", prefix, i - 1);
    if (SetScript(package, name, "Show")) {
        i = 1;
        do {
            sprintf(name, "%s%d", prefix, i);
            if (!package->FindObjectByName(name)) break;
            ++i;
        } while (true);
        sprintf(name, "%s%d", prefix, i - 1);
        SetScript(package, name, "Show");
    }
    return 0;
}
int PackageHandler::GetObjectListIndex(char *prefix) {
    char name[64];
    int i = 1;
    do {
        sprintf(name, "%s%d", prefix, i);
        FEObject *object = package->FindObjectByName(name);
        if (object && object->currentScript && !strcasecmp(object->currentScript->name, "Show")) break;
        ++i;
    } while (true);
    return i;
}
#endif
