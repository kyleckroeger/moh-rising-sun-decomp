// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "TARExtension.h"
#include "VerbosityControlInit.h"

extern VerbosityControlView tarControl __asm__("_Q24EAGL12TARExtension.sVerbosityControl");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        EAGL::TexGenState &gens = EAGL::TARExtension::gTexGens;
        for (int i = 0; i < 8; ++i) {
            gens.type[i] = GX_TG_MTX2x4;
            gens.source[i] = (GXTexGenSrc)(i + GX_TG_TEX0);
            gens.matrix[i] = GX_IDENTITY;
            gens.normalize[i] = 0;
            gens.postMatrix[i] = GX_PTIDENTITY;
        }
        tarControl.initialize(4);
    }
}
