// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "FEMinList.h"
#include "PlacementNew.h"

extern FEMinList nodePool __asm__("ObjDataPool");
extern unsigned char MaximumObjData[148];
extern "C" void constructImageData(void *) __asm__("__18FEColoredImageData");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (&nodePool) FEMinList;
        constructImageData(MaximumObjData);
    }
}

GAME_STARTUP("_8FEObject.pDestructorCallback");
