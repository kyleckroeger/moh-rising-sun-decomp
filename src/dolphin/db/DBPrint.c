// AI-assisted adaptation of Frontline v1.0, dolsdk2001/db/db.c.
// Attribution and GR8E69 changes in docs/research/frontline-library.md.
#include <dolphin/base/PPCArch.h>
#include <dolphin/db.h>
#include <dolphin/os.h>

BOOL __DBIsExceptionMarked(__OSException exception)
{
    u32 mask = (1 << exception);
    return __DBInterface->exceptionMask & mask;
}

void DBPrintf(char *str, ...) {}
