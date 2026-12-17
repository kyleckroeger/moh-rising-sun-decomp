// AI-assisted reconstruction of the print device and channel dispatch.
#include <stdio.h>
#include <stdarg.h>

#include "RealPrint.h"

struct PrintChannelView {
    const char* name;
    unsigned int enabled : 1;
    unsigned int group : 1;
    unsigned int flags : 30;
};

extern PrintChannelView PRINTchannellist[64];
extern int PRINTinitialized;
extern "C" void PRINT_setchannelstate(PRINTCHANNEL, int);
extern "C" void PRINT_setdevicestate(PRINTDEVICE, int);

static void PRINT_movedevice(PRINTDEVICE index, int state) {
    PRINTdevicelist[index].enabled = state;
}

static void PRINT_movechannel(PRINTCHANNEL index, int state) {
    int i;
    // Channel zero addresses all channels. Channel one selects the group bit.
    if (index == 0) {
        for (i = 0; i < 64; ++i)
            PRINTchannellist[i].enabled = state != 0;
    } else if (index == 1) {
        for (i = 0; i < 64; ++i) {
            if (PRINTchannellist[i].group)
                PRINTchannellist[i].enabled = state != 0;
        }
    } else {
        PRINTchannellist[index].enabled = state != 0;
    }
}

extern "C" void PRINT_init() {
    if (!PRINTinitialized) {
        PRINTinitialized = 1;
        int i;
        for (i = 0; i < 8; ++i)
            PRINTdevicelist[i].enabled = 0;
        for (i = 0; i < 64; ++i)
            PRINTchannellist[i].enabled = 0;
        for (i = 4; i < 8; ++i) {
            PRINTdevicelist[i].name = 0;
            PRINTdevicelist[i].print = 0;
        }
        for (i = 14; i < 64; ++i) {
            PRINTchannellist[i].name = 0;
            PRINTchannellist[i].group = 0;
        }
        PRINT_setchannelstate((PRINTCHANNEL)2, 1);
        PRINT_setdevicestate((PRINTDEVICE)1, 1);
    }
}

extern "C" void PRINT_vstring(PRINTCHANNEL channel, const char* format, va_list args) {
    char text[8192];
    if (!PRINTinitialized)
        PRINT_init();
    if (PRINTchannellist[channel].enabled) {
        vsprintf(text, format, args);
        for (int i = 0; i < 8; ++i) {
            if (PRINTdevicelist[i].enabled && PRINTdevicelist[i].print)
                PRINTdevicelist[i].print(channel, text);
        }
    }
}

/* inferred: va_start written as a copy of the record __builtin_saveregs builds,
   so the copy is inline; the header's __builtin_memcpy form calls memcpy here. */
#define VA_START(ap) (*(ap) = *(__va_list_tag*)__builtin_saveregs())

extern "C" {
void PRINT_string(PRINTCHANNEL channel, const char* format, ...) {
    va_list args;

    VA_START(args);
    PRINT_vstring(channel, format, args);
    va_end(args);
}
}

extern "C" void PRINT_setdevicestate(PRINTDEVICE index, int state) {
    if (PRINTdevicelist[index].print) {
        if (!PRINTinitialized)
            PRINT_init();
        PRINT_movedevice(index, state);
    }
}

extern "C" void PRINT_setchannelstate(PRINTCHANNEL index, int state) {
    if (!PRINTinitialized)
        PRINT_init();
    PRINT_movechannel(index, state);
}
