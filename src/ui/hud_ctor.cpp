// AI-assisted reconstruction from GR8E69. See docs/research/hud-drawing.md.
#if defined(DECOMP_COMPARE)
#include "HeadsUpDisplay.h"

CHeadsUpDisplay::CHeadsUpDisplay() {
    ++bulletTextCount;
    unknown7c4 = 100.0f;
    rect10.Set(0.0f, 1.0f, 0.0f);
    unknown7d4 = 1.0f;
    state7ac = 0;
    unknown804 = 4.5f;
    unknown808 = 1;
    lastHealth = 0.0f;
    unknown7c8 = 1.0f;
    unknown7cc = 0.0f;
    unknown7d0 = 1.0f;
    compassState = InterfaceStateUnknown;
    ammoState = InterfaceStateUnknown;
    compassTime = 4.5f;
    ammoTime = 4.5f;
    unknown7ec = 4.5f;
    unknown80c = 0.0f;
    lastReserveAmmo = 0;
    lastClipAmmo = 0;
    lastGrenades = 0;
    lastWeapon = 0;
    unknown83c = 0;
    player = 0;
    bulletText = 0;
}
#endif
