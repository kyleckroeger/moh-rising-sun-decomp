// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#ifdef DECOMP_COMPARE
#include "EAFileSystemOptions.h"
#include "StaticInitialization.h"

extern "C" void *memset(void *, int, unsigned int, ...);
extern char *ReadFileThreadStack;
extern int ReadFileThreadStackSize;

extern FILESYSOPTSVIEW gFileSysOpts;

static inline void Defaults(FILESYSOPTSVIEW &options) {
    memset(&options, 0, sizeof(options));
    options.size = sizeof(options);
}

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        FILESYSOPTSVIEW options;
        Defaults(options);
        options.threadStack = ReadFileThreadStack;
        options.threadStackSize = ReadFileThreadStackSize;
        gFileSysOpts = options;
    }
}
#endif
