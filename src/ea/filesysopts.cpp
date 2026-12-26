// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#include "EACore.h"
#include "StaticInitialization.h"

extern char *ReadFileThreadStack;
extern int ReadFileThreadStackSize;
FILESYSOPTS gFileSysOpts;

extern "C" int FILESYS_getopts(FILESYSOPTS *options) {
    int size = options->size;
    if (size > (int)sizeof(FILESYSOPTS))
        MEM_clear(options, size);
    gFileSysOpts.threadStack = ReadFileThreadStack;
    gFileSysOpts.threadStackSize = ReadFileThreadStackSize;
    MEM_copy(options, &gFileSysOpts, size);
    return 1;
}

// The original calls it as a variable-argument function.
extern "C" void *memset(void *, int, unsigned int, ...);

// The defaults, set by the file's startup code. The helper's name is inferred.
static inline void Defaults(FILESYSOPTS &options) {
    int size = sizeof(options);
    memset(&options, 0, size);
    options.size = size;
}

static void initialize(int, int) GAME_FILE_INITIALIZER;

static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        FILESYSOPTS options;
        Defaults(options);
        options.threadStack = ReadFileThreadStack;
        options.threadStackSize = ReadFileThreadStackSize;
        gFileSysOpts = options;
    }
}

GAME_STARTUP("FILESYS_getopts");
