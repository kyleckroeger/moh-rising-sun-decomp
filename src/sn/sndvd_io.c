// AI-assisted C reconstruction of the GR8E69 SN DVD callbacks.
// See docs/research/sn-io.md.
typedef unsigned int u32;
extern void DisDvdBP(void);
extern void EnaDvdBP(void);

#define DI_REG(offset) (*(volatile u32*)(0xCC006000 + (offset)))

extern unsigned char g_aBuffer[32];
static int g_nDvdError;
static int g_nDvdCurrOffset;
static int g_nDvdReadLength;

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
