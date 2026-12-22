// AI-assisted adaptation of Frontline v1.0, tww/dolphin/os/OSReboot.c.
// Attribution and GR8E69 changes in docs/research/frontline-library.md.
#include <dolphin.h>
#include <dolphin/os.h>
#include "__os.h"

#include <dolphin/dvd.h>
#include <dolphin/ai.h>

extern void __DVDPrepareResetAsync(DVDCBCallback);
extern void* SaveStart;
extern void* SaveEnd;
extern u32 BOOT_REGION_START AT_ADDRESS(0x812FDFF0);
extern u32 BOOT_REGION_END AT_ADDRESS(0x812FDFEC);
extern u8 OS_REBOOT_BOOL AT_ADDRESS(0x800030E2);
extern u32 UNK_817FFFF8 AT_ADDRESS(0x817FFFF8);
extern u32 UNK_817FFFFC AT_ADDRESS(0x817FFFFC);

#define OS_BOOTROM_ADDR 0x81300000

typedef struct _ApploaderHeader {
    char date[16];
    u32 entry;
    u32 size;
    u32 rebootSize;
    u32 reserved2;
} ApploaderHeader;

static ApploaderHeader Header ATTRIBUTE_ALIGN(32);
static volatile BOOL Prepared;

// AI-assisted selection from PrimeDecomp/prime, extern/sdk/dolphin/os/OSReboot.c.
// GR8E69 gives Run local binding. See docs/Dolphin.md and LICENSE.PrimeDecomp.
static asm void Run(void *entrypoint) {
  // clang-format off
  nofralloc
  sync
  isync
  mtlr r3
  blr
  // clang-format on
}

static void Callback(s32 result, struct DVDCommandBlock* block) { Prepared = TRUE; }

static inline void WaitForRead(DVDCommandBlock* block) {
    OSTime start = OSGetTime();
    while (DVDGetCommandBlockStatus(block) != DVD_STATE_END) {
        if (!DVDCheckDisk() || OSGetTime() - start > OS_TIMER_CLOCK)
            __OSDoHotReset(UNK_817FFFFC);
    }
}

void __OSReboot(u32 resetCode, u32 bootDol) {
    OSContext exceptionContext;
    DVDCommandBlock stream;
    DVDCommandBlock headerCmd;
    DVDCommandBlock dvdCmd;
    u32 numBytes;
    u32 offset;
    OSTime start;

    OSDisableInterrupts();
    UNK_817FFFFC = 0;
    UNK_817FFFF8 = 0;
    OS_REBOOT_BOOL = TRUE;
    BOOT_REGION_START = (u32)SaveStart;
    BOOT_REGION_END = (u32)SaveEnd;
    OSClearContext(&exceptionContext);
    OSSetCurrentContext(&exceptionContext);
    DVDInit();
    DVDSetAutoInvalidation(TRUE);
    DVDResume();

    Prepared = FALSE;
    __DVDPrepareResetAsync(Callback);
    __OSMaskInterrupts(0xffffffe0);
    __OSUnmaskInterrupts(0x400);
    OSEnableInterrupts();

    start = OSGetTime();
    while (Prepared != TRUE) {
        if (!DVDCheckDisk() || OSGetTime() - start > OS_TIMER_CLOCK)
            __OSDoHotReset(UNK_817FFFFC);
    }

    if (!__OSIsGcam && (DVDGetCurrentDiskID()->streaming ? TRUE : FALSE)) {
        AISetStreamVolLeft(0);
        AISetStreamVolRight(0);
        DVDCancelStreamAsync(&stream, NULL);
        WaitForRead(&stream);
        AISetStreamPlayState(0);
    }

    DVDReadAbsAsyncPrio(&headerCmd, &Header, 32, 0x2440, NULL, 0);
    WaitForRead(&headerCmd);

    offset = Header.size + 0x20;
    numBytes = OSRoundUp32B(Header.rebootSize);
    DVDReadAbsAsyncPrio(&dvdCmd, (void*)OS_BOOTROM_ADDR, numBytes, 0x2440 + offset, NULL, 0);
    WaitForRead(&dvdCmd);
    ICInvalidateRange((void*)OS_BOOTROM_ADDR, numBytes);
    OSDisableInterrupts();
    ICFlashInvalidate();
    Run((void*)OS_BOOTROM_ADDR);
}
