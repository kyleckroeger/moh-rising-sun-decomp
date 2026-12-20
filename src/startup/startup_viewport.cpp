// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "VerbosityControlInit.h"

struct MatrixView {
    float values[16];
};
extern MatrixView projection __asm__("_12EAGLInternal.gGlobalProjectionMatrix");
extern const MatrixView identitymatrix4;
extern VerbosityControlView viewport __asm__("_Q24EAGL17ViewPortExtension.sVerbosityControl");
extern unsigned int screenColour __asm__("_Q212EAGLInternal15ViewPortPrivate.gScreenColour");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        projection = identitymatrix4;
        screenColour = 0x12345678;
        viewport.initialize(4);
    }
}
