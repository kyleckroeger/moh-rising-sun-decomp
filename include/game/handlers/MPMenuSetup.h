#ifndef GAME_MP_MENU_SETUP_H
#define GAME_MP_MENU_SETUP_H
#include "GameSettings.h"

// The menus use a 20-byte stride from the settings block, four bytes before players[0].
struct MenuPlayer {
    unsigned char options[8];
    unsigned char team;
    unsigned char skin;
    unsigned char unknown0a[10];
};
struct MenuSlot {
    signed char skin;
    int human;
    unsigned char unknown08[12];
};
static inline MenuPlayer *Players() { return (MenuPlayer *)g_GameSettings.profile->unknown_3201c; }
static inline MenuSlot *Slots() { return (MenuSlot *)g_GameSettings.profile->table_32140; }
static inline void ClearPlayerBits(unsigned char &bits) {
    int value = bits;
    value &= ~0xf;
    bits = value;
}
#endif
