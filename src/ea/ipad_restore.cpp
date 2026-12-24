// AI-assisted pad cleanup; see docs/research/card-interface-lifecycle.md.
struct PadStatusView { unsigned char unknown00[10]; signed char error; unsigned char padding; };
extern PadStatusView vgPadStatus[4], gPadStatus[4];
extern int giPADStarted;
extern void (*OldCallBack)();
extern "C" {
void *PADSetSamplingCallback(void (*)());
void SISetSamplingRate(int);
void MEM_fill(void *,int,int);
}

int iPAD_restore() {
    if (!giPADStarted) {
        PADSetSamplingCallback(OldCallBack);
        SISetSamplingRate(0);
        MEM_fill(vgPadStatus, 0, sizeof(vgPadStatus));
        MEM_fill(gPadStatus, 0, sizeof(gPadStatus));

        PadStatusView *visible = vgPadStatus;
        // The single-pass block keeps the two array bases in the original order.
        do {
            PadStatusView *raw = gPadStatus;
            signed char offline = -1;
            for (int i = 0; i < 4; ++i) {
                visible[i].error = offline;
                raw[i].error = offline;
            }
        } while (false);
    }
    return 1;
}
