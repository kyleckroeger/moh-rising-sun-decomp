#ifndef GAME_FOG_H
#define GAME_FOG_H

// AI-assisted scoped storage view from GR8E69; see docs/Script.md.
// The two planes are inferred from Frontline's CFog and from the two w components that the constructor sets. The other
// member names are descriptive.
#include "Color.h"
#include "Frustum.h"
struct CFog {
    CPlane nearPlane;
    CPlane farPlane;     // +0x20
    int unknown40;
    CColor colour;
    int mode; // +0x48, mode 1 selects linear fog in CDrawContext::GetFogValue.
    unsigned char unknown4c[4];
    float start;
    unsigned char unknown54[4];
    float end;
    int unknown5c;
    CFog(); // Inline in Screen.cpp, which defines the only one.
    CColor GetColour() const { return colour; } // Inferred: the script reads each channel through a copy.
    void SetW();
    void Enable(bool); // Inferred inline forwarding to the current render context.
};

extern CFog g_fog;
typedef char CFogSizeCheck[sizeof(CFog) == 0x60 ? 1 : -1];

#endif
