// AI-assisted GR8E69 reconstruction. See docs/Frontend.md.
#include "GbaThread.h"

struct PADStatus {
    unsigned short button;
    u8 unknown02[8];
    s8 err;
    u8 unknown0b;
};
extern "C" int PADReset(u32);
extern "C" void *memcpy(void *, const void *, unsigned int);
extern u8 InputValid[4];
extern u32 InputData[4];
extern u8 Pos[512];

void GBAComms_Loop(PADStatus *pads) {
    u32 reset = 0;
    for (int i = 0; i < 4; ++i) {
        if (!Param[i].busy) {
            if (Param[i].deviceType == 0x40000) {
                switch (Param[i].state) {
                case 0:
                    if (!Param[i].linked) {
                        OSSendMessage(&Param[i].queue, (OSMessage)7, 1);
                    } else {
                        memcpy(Param[i].data, Pos, sizeof(Param[i].data));
                        OSSendMessage(&Param[i].queue, (OSMessage)10, 1);
                    }
                    break;
                // The original tests state 3 separately despite the identical actions.
                case 3:
                    Param[i].deviceType = 0;
                    break;
                default:
                    Param[i].deviceType = 0;
                    break;
                }
            } else if (!Param[i].deviceType) {
                OSSendMessage(&Param[i].queue, (OSMessage)6, 1);
            } else {
                switch (pads[i].err) {
                case 0:
                    InputValid[i] = 1;
                    InputData[i] = pads[i].button;
                    break;
                case -1:
                    Param[i].deviceType = 0;
                    reset |= 0x80000000u >> i;
                    break;
                }
            }
        }
    }
    if (reset)
        PADReset(reset);
    u8 status;
    if (GBAGetStatus(1, &status) == 1) {
        GBAInit();
        unsigned long host = OSGetTick();
        HostID = host;
        unsigned long session = OSGetTick();
        SESSION_ID = session;
    }
}
