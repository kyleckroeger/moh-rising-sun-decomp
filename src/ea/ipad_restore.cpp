// AI-assisted pad cleanup; see docs/research/card-interface-lifecycle.md.
struct PadStatusView { unsigned char unknown00[10]; signed char error; unsigned char padding; };
extern PadStatusView vgPadStatus[4],gPadStatus[4];
extern int giPADStarted;
extern void (*OldCallBack)();
extern "C" {
void *PADSetSamplingCallback(void (*)());
void SISetSamplingRate(int);
void MEM_fill(void *,int,int);
}
#ifdef DECOMP_COMPARE
int iPAD_restore() {
    if (!giPADStarted) {
        PADSetSamplingCallback(OldCallBack); SISetSamplingRate(0);
        MEM_fill(vgPadStatus,0,sizeof(vgPadStatus));
        MEM_fill(gPadStatus,0,sizeof(gPadStatus));
        PadStatusView *raw = gPadStatus;
        for (int i = 0; i < 4; ++i) {
            PadStatusView *pad = &vgPadStatus[i];
            pad->error = -1;
            raw[i].error = -1;
        }
    }
    return 1;
}
#endif
