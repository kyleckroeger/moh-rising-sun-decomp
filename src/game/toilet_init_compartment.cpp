// AI-assisted GR8E69 reconstruction. See docs/Loading.md#toilet.
#include "Toilet.h"
#include <stdio.h>

extern char *szTLT_CompartmentBigFileName;
extern "C" bool FILESYS_addbigsync(const char *, int, int, int *);
// The delete call receives the handle returned by FILESYS_addbigsync.
extern "C" bool FILESYS_delbigsync(int, int);
extern "C" void *FILE_loadbigheader(const char *, int);

int TLT_InitCompartment() {
    if (g_toilet.compartmentHandle)
        FILESYS_delbigsync(g_toilet.compartmentHandle, 100);
    char path[128];
    sprintf(path, "data\\%d\\%d_%d\\%s", g_toilet.mission, g_toilet.mission, g_toilet.stage, szTLT_CompartmentBigFileName);
    FILESYS_addbigsync(path, 1024, 100, &g_toilet.compartmentHandle);
    g_toilet.compartmentBigFile = FILE_loadbigheader(path, 1024);
    return 1;
}
