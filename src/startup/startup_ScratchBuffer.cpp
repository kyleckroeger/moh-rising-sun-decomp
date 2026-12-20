// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
struct ScratchBufferView {
    unsigned int words[3];
};
extern ScratchBufferView buffers[3] __asm__("_Q28EAGLAnim19ScratchBufferHelper.mScratchBuffers");

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        ScratchBufferView *p = buffers;
        for (int i = 0; i < 3; ++i, ++p) {
            p->words[0] = 0;
            p->words[1] = 0;
            p->words[2] = 0;
        }
    }
}
