#ifndef GAME_BOOT_CLOCK_H
#define GAME_BOOT_CLOCK_H
// The OS stores the bus clock at 0x800000f8. Timer ticks take four bus cycles.
struct BootClock {
    unsigned char unknown[248];
    unsigned int busClock;
};
#endif
