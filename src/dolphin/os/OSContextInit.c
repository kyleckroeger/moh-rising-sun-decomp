// AI-assisted adaptation of dolsdk2004 OSContext.c. See docs/Dolphin.md.
#include <dolphin.h>
#include <dolphin/os.h>
#include "os/__os.h"

extern void OSSwitchFPUContext(__OSException, OSContext*);
extern void DBPrintf(char*, ...);

volatile OSContext* __OSFPUContext AT_ADDRESS(OS_BASE_CACHED | 0x00D8);

void __OSContextInit(void) {
    __OSSetExceptionHandler(__OS_EXCEPTION_FLOATING_POINT, OSSwitchFPUContext);
    __OSFPUContext = NULL;
    DBPrintf("FPU-unavailable handler installed\n");
}
