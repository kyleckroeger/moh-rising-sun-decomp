// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#include "EAFileSystemOptions.h"
#include "StaticInitialization.h"

extern "C" void MEM_clear(void *, int);
extern "C" void MEM_copy(void *, const void *, int);
extern char *ReadFileThreadStack;
extern int ReadFileThreadStackSize;
FILESYSOPTSVIEW gFileSysOpts;

extern "C" int FILESYS_getopts(FILESYSOPTSVIEW *options) {
    int size = options->size;
    if (size > (int)sizeof(FILESYSOPTSVIEW))
        MEM_clear(options, size);
    gFileSysOpts.threadStack = ReadFileThreadStack;
    gFileSysOpts.threadStackSize = ReadFileThreadStackSize;
    MEM_copy(options, &gFileSysOpts, size);
    return 1;
}

// The defaults, set by the file's startup code. The helper's name is inferred.
extern "C" void *memset(void *, int, unsigned int, ...);

static inline void Defaults(FILESYSOPTSVIEW &options) {
    int size = sizeof(options);
    memset(&options, 0, size);
    options.size = size;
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

GAME_STARTUP("FILESYS_getopts");
