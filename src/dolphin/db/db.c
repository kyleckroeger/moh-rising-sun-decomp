// AI-assisted adaptation of dolsdk2004 src/db/db.c (see docs/Dolphin.md) and Frontline v1.0
// dolsdk2001/db/db.c. Attribution and GR8E69 changes in docs/research/frontline-library.md.
#include <dolphin/base/PPCArch.h>
#include <dolphin/db.h>
#include <dolphin/os.h>

BOOL DBVerbose;
struct DBInterface* __DBInterface;

void DBInit(void)
{
    __DBInterface = OSPhysicalToCached(0x40);
    __DBInterface->ExceptionDestination = (void *)OSCachedToPhysical(__DBExceptionDestination);
    DBVerbose = TRUE;
}

void __DBExceptionDestinationAux(void)
{
    u32 *contextAddr;
    OSContext *context;

    contextAddr = (void *)0xC0;
    context = OSPhysicalToCached(*contextAddr);
    OSReport("DBExceptionDestination\n");
    OSDumpContext(context);
    PPCHalt();
}

extern void __DBExceptionDestinationAux(void);

asm void __DBExceptionDestination(void) {
    nofralloc
    mfmsr r3
    ori r3, r3, 0x30
    mtmsr r3
    b __DBExceptionDestinationAux
}

BOOL __DBIsExceptionMarked(__OSException exception)
{
    u32 mask = (1 << exception);
    return __DBInterface->exceptionMask & mask;
}

void DBPrintf(char *str, ...) {}
