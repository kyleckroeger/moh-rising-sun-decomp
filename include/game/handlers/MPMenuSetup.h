#ifndef GAME_MP_MENU_SETUP_H
#define GAME_MP_MENU_SETUP_H
#include "GameSettings.h"

static inline SMPPlayerData *Players() { return MPSetup()->players; }
static inline SMPBotSlot *Slots() { return g_GameSettings.profile->botSlots; }
static inline void ClearPlayerBits(unsigned char &bits) {
    int value = bits;
    value &= ~0xf;
    bits = value;
}
#endif
