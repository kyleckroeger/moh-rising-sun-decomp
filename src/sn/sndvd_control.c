// AI-assisted C reconstruction of the GR8E69 SN DVD controls.
// See docs/research/sn-io.md.
extern void DisDvdBP(void);
extern void EnaDvdBP(void);
struct OSContext;
typedef void (*ExceptionHandler)(unsigned char, struct OSContext *);
extern void DSIExcHandler(unsigned char, struct OSContext *);
extern ExceptionHandler __OSSetExceptionHandler(unsigned char exception, ExceptionHandler handler);
extern int SN_DSI;
extern int g_nDvdError;
extern int g_nDvdCurrOffset;
extern int g_nDvdAudioCfg;
static int g_nBaseOffset;
static unsigned char g_nEmuState;
static unsigned char g_nLidState;
extern int g_hDVD;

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
