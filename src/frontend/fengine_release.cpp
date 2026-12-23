// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
#include "FEngine.h"
#include "FEngObjects.h"
#include "ShellManager.h"
#include <string.h>
// The same trivial element view used by SetNumJoyPads; no element destructor.
class FEJoyPad { public: FEJoyPad(); unsigned char state[136]; };
// Inferred inline helper.
static inline void Purge(FEMinList &list) {
    FEMinNode *node = list.RemHead();
    while (node) {
        delete node;
        node = list.RemHead();
    }
}
void FEngine::ReleaseAll() {
    FEPackageList &list = (FEPackageList &)packages;
    while (true) {
        FEPackage *package = (FEPackage *)list.head;
        if (package) {
            package->Shutdown(game);
            list.RemovePackage(package);
            delete package;
        } else break;
    }
    Purge(idlePackages);
    Purge(libraries);
    Purge(messageQueue);
    if (joyPads) delete[] joyPads;
    joyPads = 0;
    joyPadCount = 0;
    unknown_5264 = 0;
    unknown_44 = 0;
    unknown_40 = 0;
    markerCount = 0;
    memset(markers, 0, sizeof(markers));
    lastButtonIndex = 0;
    memset(lastButtons, 0, sizeof(lastButtons));
    Purge(typeLib.types);
}
