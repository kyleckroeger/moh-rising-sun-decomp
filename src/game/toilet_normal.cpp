// AI-assisted GR8E69 reconstruction. See docs/Loading.md#toilet.
#include "Toilet.h"
#include <stdio.h>
#include <string.h>

extern "C" int FILE_sizez(const char *);
extern "C" void *FILE_loadz(const char *, int);
extern int s_ignoreLoadFileNormalLocked;
void DebugMsg(const char *, ...);

void TLT_ForceLoadFileNormalLocked(bool ignore) {
    s_ignoreLoadFileNormalLocked = ignore;
}

void *TLT_LoadFileNormal(const char *name, int *size, int flags) {
    // The lock reports an unexpected synchronous load but still permits it.
    if (!s_ignoreLoadFileNormalLocked && g_toilet.loadFileNormalLocked)
        DebugMsg("TLT_LoadFileNormal is locked on %s\n", name);
    if (!name || !*name)
        return 0;
    char buffer[256];
    const char *colon = strchr(name, ':');
    if (!colon)
        colon = name;
    else
        ++colon;
    sprintf(buffer, "%s", colon);
    name = buffer;
    if (size)
        *size = FILE_sizez(name);
    return FILE_loadz(name, flags | 1024);
}
