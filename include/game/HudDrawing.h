// Views of GR8E69 HUD drawing records. See docs/research/hud-drawing.md.
#ifndef GAME_HUD_DRAWING_H
#define GAME_HUD_DRAWING_H
#include "HeadsUpDisplay.h"
#include "Screen.h"
#include "Font.h"
#include "Sprite.h"

struct _spritepolyvert {
    float u, v, x, y, z;
    struct { unsigned char r, g, b, a; } color;
};

// Offsets relative to the player node. Only the words read by the HUD are named.
struct HudPlayerState {
    char unknown000[3396];
    unsigned int options;
    char unknownD48[4];
    unsigned int flags;
    char unknownD50[4];
    float flashTime;
};

struct ViewportRect {
    float left, top, right, bottom, width, height;
};
extern ViewportRect g_viewport;
extern int g_NumPlayers;
extern int g_bInMultiplayerMode;
extern int g_bCoopMultiplayer;
extern _spritepolyvert TempVerts[24];
extern "C" float floorf(float);
extern "C" int sprintf(char *, const char *, ...);

#endif
