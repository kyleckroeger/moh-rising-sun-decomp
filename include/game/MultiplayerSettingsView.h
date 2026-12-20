// AI-assisted scoped view of the co-op start paths. See docs/research/frontend-promotions.md.
#ifndef GAME_MULTIPLAYER_SETTINGS_VIEW_H
#define GAME_MULTIPLAYER_SETTINGS_VIEW_H
#include "GameSettings.h"

// Both handlers use a pointer to +0x3201c and update the word at +0x58.
// The descriptive fields below overlay existing SCoreGameSettings members.
struct MultiplayerSettingsView {
    unsigned char unknown[4]; // +0, unknown_3201c
    SMPPlayerSlot players[4];
    int unknown_54;
    int flags; // +0x58, field_32074
};

static inline MultiplayerSettingsView &MultiplayerSettings() {
    return *(MultiplayerSettingsView *)((unsigned char *)g_GameSettings.profile + 0x3201c);
}
#endif
