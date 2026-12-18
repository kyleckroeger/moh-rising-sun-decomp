#ifndef GAME_REAL_PRINT_H
#define GAME_REAL_PRINT_H

// The top bits of the device and channel words are updated in printstr.cpp.
enum PRINTCHANNEL {};
enum PRINTDEVICE {};

struct PrintDeviceView {
    const char* name;
    void (*print)(PRINTCHANNEL, const char*);
    unsigned int enabled : 1;
    unsigned int flags : 31;
};

extern PrintDeviceView PRINTdevicelist[8];

#endif
