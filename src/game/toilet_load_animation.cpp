// AI-assisted GR8E69 reconstruction. See docs/Loading.md#toilet.
#include "Toilet.h"
#include <stdio.h>

extern char *szTLT_AnimationBankFileName;
void TLT_LoadFile_Async_Start(const char *, int);

static int TLT_Load_StartAnimation() {
    char path[128];
    sprintf(path, "data\\%d\\%d_%d\\%s", g_toilet.mission, g_toilet.mission, g_toilet.stage, szTLT_AnimationBankFileName);
    TLT_LoadFile_Async_Start(path, 0);
    return 1;
}
