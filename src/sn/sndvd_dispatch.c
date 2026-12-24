// AI-assisted GR8E69 reconstruction. See docs/research/sn-io.md.
#include "SNDebugBreak.h"

typedef unsigned int u32;
typedef unsigned char u8;

struct OSContext {
    u32 gpr[32];
    u8 other[280];
    u32 *srr0;
};

void DisDvdBP(void);
void EnaDvdBP(void);
void ForceDvdTcIrq(void *);
void ForceDvdDeIrq(void);
int CheckSeekOffset(int);
void DvdCallback(int);
int PCreadAsyncInit(int, u8 *, u32, void (*)(int), u32, int);
void OSLoadContext(struct OSContext *);
void OSReport(const char *, ...);
extern u8 g_aBuffer[32];
extern int g_nDvdError;
extern int g_nDvdReadLength;
extern int g_nDvdAudioCfg;
extern int g_hDVD;
extern int g_nBaseOffset;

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
