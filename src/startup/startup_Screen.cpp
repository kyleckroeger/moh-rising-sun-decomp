// AI-assisted reconstruction from GR8E69 Screen.cpp. See docs/Rendering.md.
#ifdef DECOMP_COMPARE
#include "StaticInitialization.h"
#include "Color.h"

struct FogInitView {
    unsigned char unknown00[12];
    float w0;
    unsigned char unknown10[28];
    float w1;
    unsigned char unknown30[16];
    int field40;
    CColor colour;
};
extern FogInitView g_fog;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        g_fog.w0 = 1.0f;
        g_fog.w1 = 1.0f;
        g_fog.field40 = 0;
        CColor &colour = g_fog.colour;
        colour.r = 0;
        colour.g = 0;
        colour.b = 0;
        colour.a = 255;
    }
}
#endif
