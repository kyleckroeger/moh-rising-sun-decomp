// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#include "EAFileSystemOptions.h"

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
