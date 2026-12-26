// SN's DVD emulation (sndvd.c): a data breakpoint on the disc interface's control register traps each command, which then
// reads from the host. AI-assisted reconstruction from GR8E69. See docs/research/sn-io.md.
#include "SNDebugBreak.h"

typedef unsigned int u32;
typedef unsigned char u8;

struct OSContext {
    u32 gpr[32];
    u8 other[280];
    u32 *srr0;
};

typedef void (*ExceptionHandler)(u8, struct OSContext *);
extern ExceptionHandler __OSSetExceptionHandler(u8 exception, ExceptionHandler handler);
void OSLoadContext(struct OSContext *);
void OSReport(const char *, ...);
int PCreadAsyncInit(int, u8 *, u32, void (*)(int), u32, int);
extern int SN_DSI;

#define DI_REG(offset) (*(volatile u32*)(0xCC006000 + (offset)))

static int g_hDVD = 0;
static int g_nDvdAudioCfg;
static u8 g_aBuffer[32] __attribute__((aligned(32)));
static int g_nDvdError;
static int g_nDvdCurrOffset;
static int g_nDvdReadLength;
static int g_nBaseOffset;
static u8 g_nEmuState;
static u8 g_nLidState;

static inline void SetDataBreakpoint(u32 address) {
    // Load the data breakpoint operand from its stack slot before writing DABR.
    __asm__ volatile ("lwz 3,%0\n\tmtspr 1013,3\n\tisync"
                      : : "m"(address) : "r3", "memory");
}

static void DisDvdBP(void) {
    SetDataBreakpoint(0);
}

static void EnaDvdBP(void) {
    // Watch writes to the disc interface control register.
    SetDataBreakpoint(0xcc00601c | 2);
}

static void ForceDvdTcIrq(void *buffer) {
    DisDvdBP();
    DI_REG(0x08) = 0x12000000;
    DI_REG(0x0c) = 0;
    DI_REG(0x10) = 32;
    DI_REG(0x18) = 32;
    DI_REG(0x14) = (u32)buffer;
    DI_REG(0x1c) = 3;
    EnaDvdBP();
}

static void ForceDvdDeIrq(void) {
    DisDvdBP();
    DI_REG(0x08) = 0;
    DI_REG(0x1c) = 1;
    EnaDvdBP();
}

static void DvdCallback(int count) {
    count = (count + 31) & ~31;
    if (count == g_nDvdReadLength) {
        g_nDvdError = 0;
        g_nDvdCurrOffset += count;
        ForceDvdTcIrq(g_aBuffer);
    } else {
        g_nDvdCurrOffset = -1;
        g_nDvdError = 0x31100;
        ForceDvdDeIrq();
    }
}

static int CheckSeekOffset(int offset) {
    if (offset >= 0x57060000)
        return 0x52100;
    return 0;
}

static void DSIHandler(u8, struct OSContext *, u32, u32);

// Context offsets and GQR numbers follow the Dolphin OS exception convention.
#define SAVE_GQR(number, offset) "mfspr 0,912+" #number "\n\tstw 0," #offset "(4)\n\t"

static void __attribute__((naked)) DSIExcHandler(unsigned char exception, struct OSContext *context) {
    // Only the data breakpoint takes the DVD path. The OS already saved r3-r5.
    __asm__ volatile (
        "mfdsisr 5\n\t"
        "rlwinm. 5,5,10,31,31\n\t"
        "beq NotDvdDsi\n\t"
        "stw 0,0(4)\n\t"
        "stw 1,4(4)\n\t"
        "stw 2,8(4)\n\t"
        "stmw 6,24(4)\n\t"
        SAVE_GQR(1, 424)
        SAVE_GQR(2, 428)
        SAVE_GQR(3, 432)
        SAVE_GQR(4, 436)
        SAVE_GQR(5, 440)
        SAVE_GQR(6, 444)
        SAVE_GQR(7, 448)
        "mfdsisr 5\n\t"
        "mfdar 6\n\t"
        "b DSIHandler\n"
        // Other storage exceptions continue through the SN debugger entry.
        "NotDvdDsi:\n\t"
        "lwz 3,128(4)\n\t"
        "mtcr 3\n\t"
        "lwz 3,132(4)\n\t"
        "mtlr 3\n\t"
        "lwz 3,136(4)\n\t"
        "mtctr 3\n\t"
        "lwz 3,140(4)\n\t"
        "mtxer 3\n\t"
        "lwz 3,408(4)\n\t"
        "mtsrr0 3\n\t"
        "lwz 3,412(4)\n\t"
        "mtsrr1 3\n\t"
        "lwz 3,12(4)\n\t"
        "lwz 5,20(4)\n\t"
        "lwz 4,16(4)\n\t"
        "b DSIentry");
    // Neither branch falls through. The original retains this unreachable call.
    DSIHandler(0, 0, 0, 0);
}

static void DSIHandler(u8 exception, struct OSContext *context, u32 status, u32 address) {
    u32 *nextInstruction;
    u32 instruction = *context->srr0;
    u32 effective = instruction & 0xffff;
    u32 regs[10];
    int i, command;
    u32 offset;
    if (effective & 0x8000)
        effective |= 0xffff0000;
    effective += context->gpr[(instruction >> 16) & 31];
    if (address == 0xcc00601c) {
        for (i = 0; i < 10; ++i)
            regs[i] = *(volatile u32 *)((0x0c006000 + i * 4) | 0xc0000000);
        offset = g_nBaseOffset + (regs[3] << 2);
        command = regs[2] >> 16;
        switch (command) {
        case 0x1200:
            ForceDvdTcIrq((void *)regs[5]);
            break;
        case 0xa800:
            if (!regs[6]) {
                ForceDvdTcIrq(g_aBuffer);
            } else {
                g_nDvdError = CheckSeekOffset(offset);
                if (!g_nDvdError) {
                    g_nDvdReadLength = regs[6];
                    if (PCreadAsyncInit(g_hDVD, (u8 *)regs[5], regs[6], DvdCallback, offset, 1) == -1)
                        g_nDvdError = 0x31100;
                }
            }
            if (g_nDvdError)
                ForceDvdDeIrq();
            /* The read path rejoins the saved-context restore after calculating its resume address. */
            nextInstruction = context->srr0 + 1;
            goto restore;
        case 0xe000:
            *(volatile u32 *)0xcc006020 = g_nDvdError;
            g_nDvdError &= 0xff000000;
            ForceDvdTcIrq(g_aBuffer);
            break;
        case 0xe100:
        case 0xe200:
        case 0xe401:
            if (g_nDvdAudioCfg)
                goto passthrough;
            /* fall through */
        case 0xab00:
        case 0xe300:
            ForceDvdTcIrq(g_aBuffer);
            break;
        default:
            OSReport("Unknown DVD cmd (%08X)\n", regs[2]);
            SNDebugBreak();
            g_nDvdError = 0x52000;
            ForceDvdDeIrq();
            break;
        }
    } else {
passthrough:
        DisDvdBP();
        *(volatile u32 *)effective = context->gpr[(instruction >> 21) & 31];
        EnaDvdBP();
    }
    nextInstruction = context->srr0 + 1;
restore:
    context->srr0 = nextInstruction;
    OSLoadContext(context);
}

void SNDVDEmuInit(int handle) {
    if (handle == -32768) {
        g_hDVD = handle;
        SN_DSI = 0;
    }
}

void SNDVDEmuInitDSIHandler(void) {
    if (g_hDVD == -32768) {
        g_nDvdAudioCfg = 0;
        g_nDvdError = 0;
        g_nDvdCurrOffset = -1;
        g_nBaseOffset = 0;
        g_nLidState = 1;
        g_nEmuState = 1;
        EnaDvdBP();
        __OSSetExceptionHandler(2, DSIExcHandler);
    }
}

unsigned SNDVDEmuControl(int command) {
    unsigned changed = 0;
    if (g_hDVD != -32768)
        return 0;
    switch (command) {
        case 0:
            g_nLidState = 0;
            break;
        case 1:
            g_nLidState = 1;
            break;
        case 2:
            g_nEmuState = 0;
            DisDvdBP();
            changed = 0x80000000;
            break;
        case 3:
            g_nEmuState = 1;
            EnaDvdBP();
            changed = 0x80000000;
            break;
    }
    return changed | (g_nEmuState << 8) | g_nLidState;
}
