// AI-assisted adaptation of Frontline v1.0, dolsdk2001/db/db.c.
// Attribution and GR8E69 changes in docs/research/frontline-library.md.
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
