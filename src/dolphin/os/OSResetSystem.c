// AI-assisted adaptation of Frontline v1.0, dolphin/os/OSReset.c.
// Attribution and GR8E69 changes in docs/research/frontline-library.md.
#include <dolphin.h>
#include <dolphin/os.h>
#include "__os.h"

// The register-writing Reset routine and private queue belong to OSReset.c.
extern void Reset(u32);
extern OSResetFunctionQueue ResetFunctionQueue;
extern u32 bootThisDol;
extern void __OSReboot(u32, u32);
void LCDisable(void);

static inline int callResetFunctions(BOOL final) {
    OSResetFunctionInfo* info;
    int err = 0;
    for (info = ResetFunctionQueue.head; info != 0 && !err; info = info->next) {
        err |= !info->func(final);
    }
    err |= !__OSSyncSram();
    if (err) return 0;
    return 1;
}

static inline void KillThreads(void) {
    OSThread* thread;
    OSThread* next;

    for (thread = __OSActiveThreadQueue.head; thread; thread = next) {
        next = thread->linkActive.next;
        switch (thread->state) {
        case 1:
        case 4:
            OSCancelThread(thread);
            break;
        default:
            break;
        }
    }
}

void __OSDoHotReset(u32 resetCode) {
    OSDisableInterrupts();
    __VIRegs[1] = 0;
    ICFlashInvalidate();
    Reset(resetCode * 8);
}

void OSResetSystem(int reset, u32 resetCode, BOOL forceMenu) {
    BOOL rc;
    BOOL disableRecalibration;
    OSSram* sram;
    /* inferred: two unused locals in this revision (the original frame is 64
       bytes); their names are not known */
    BOOL enabled;
    int unused;

    OSDisableScheduler();
    __OSStopAudioSystem();
    if (reset == OS_RESET_SHUTDOWN || (reset == OS_RESET_RESTART && bootThisDol))
        disableRecalibration = __PADDisableRecalibration(TRUE);
    while (!callResetFunctions(FALSE))
        ;
    if (reset == OS_RESET_HOTRESET && forceMenu) {
        sram = __OSLockSram();
        sram->flags |= 0x40;
        __OSUnlockSram(TRUE);
        while (!__OSSyncSram())
            ;
    }
    OSDisableInterrupts();
    rc = callResetFunctions(TRUE);
    ASSERTLINE(0x117, rc);
    LCDisable();
    if (reset == OS_RESET_HOTRESET) {
        __OSDoHotReset(resetCode);
    } else if (reset == OS_RESET_RESTART) {
        u32 boot = bootThisDol;
        *(u32*)OSPhysicalToCached(0x30ec) = boot;
        if (boot)
            __PADDisableRecalibration(disableRecalibration);
        KillThreads();
        OSEnableScheduler();
        __OSReboot(resetCode, forceMenu);
    }
    KillThreads();
    memset(OSPhysicalToCached(0x40), 0, 0xcc - 0x40);
    memset(OSPhysicalToCached(0xd4), 0, 0xe8 - 0xd4);
    memset(OSPhysicalToCached(0xf4), 0, 0xf8 - 0xf4);
    memset(OSPhysicalToCached(0x3000), 0, 0xc0);
    memset(OSPhysicalToCached(0x30c8), 0, 0xd4 - 0xc8);
    memset(OSPhysicalToCached(0x30e2), 0, 1);
    __PADDisableRecalibration(disableRecalibration);
}

u32 OSGetResetCode(void) {
    if (*(u8*)OSPhysicalToCached(0x30e2))
        return 0x80000000;
    return (__PIRegs[9] & 0xFFFFFFF8) / 8;
}
