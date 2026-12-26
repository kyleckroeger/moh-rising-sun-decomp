// EA's controllers on the Dolphin pad library (ipad.cpp). The sampling callback reads each controller's status, clamped,
// into vgPadStatus unless the read failed; iPAD_update copies them for the game, resets controllers that have just been
// connected (standard ones and WaveBirds) and marks the other ports as empty.
#include "EACore.h"
#include "EAPad.h"
#include <dolphin/os.h>
#include <dolphin/si.h>

extern volatile PADStatus vgPadStatus[4];
extern int giPADStarted;
extern PADSamplingCallback OldCallBack;

void iPADVBLUpdate(void) {
    PADStatus status[4];
    int i;

    PADRead(status);
    PADClamp(status);
    for (i = 0; i < 4; i++) {
        if (status[i].err != -3)
            MEM_copy((void*)&vgPadStatus[i], &status[i], sizeof(PADStatus));
    }
}

int iPAD_init(void) {
    if (!giPADStarted) {
        giPADStarted = 1;
        MEM_fill((void*)vgPadStatus, 0, sizeof(vgPadStatus));
        MEM_fill(gPadStatus, 0, sizeof(gPadStatus));
        for (int i = 0; i < 4; i++) {
            vgPadStatus[i].err = -1;
            gPadStatus[i].err = -1;
        }
        OldCallBack = PADSetSamplingCallback(iPADVBLUpdate);
        SISetSamplingRate(0);
    }
    return 1;
}

int iPAD_restore() {
    if (!giPADStarted) {
        PADSetSamplingCallback(OldCallBack);
        SISetSamplingRate(0);
        MEM_fill((void*)vgPadStatus, 0, sizeof(vgPadStatus));
        MEM_fill(gPadStatus, 0, sizeof(gPadStatus));

        volatile PADStatus *visible = vgPadStatus;
        // The single-pass block keeps the two array bases in the original order.
        do {
            PADStatus *raw = gPadStatus;
            signed char offline = -1;
            for (int i = 0; i < 4; ++i) {
                visible[i].err = offline;
                raw[i].err = offline;
            }
        } while (false);
    }
    return 1;
}

void iPAD_update(void) {
    int i;
    unsigned long bit;
    unsigned long reset;
    int level;
    int type;

    level = OSDisableInterrupts();
    MEM_copy(gPadStatus, (void*)vgPadStatus, sizeof(gPadStatus));
    OSRestoreInterrupts(level);
    reset = 0;
    for (i = 0; i < 4; i++) {
        bit = 0x80000000 >> i;
        type = SIProbe(i);
        if (type == 0x09000000 || type == (int)0x8B100000) {
            if (gPadStatus[i].err == -1) {
                vgPadStatus[i].err = -2;
                reset |= bit;
            }
        } else {
            vgPadStatus[i].err = -1;
        }
    }
    if (reset)
        PADReset(reset);
}
