// AI-assisted GR8E69 reconstruction; see docs/research/save-popups.md.
#include "SaveGamePopups.h"
#include "FengInterface.h"
#include "Screen.h"
#include <math.h>
// DrawPoly's original type tag and observed 24-byte vertex layout. Fields are descriptive.
struct _spritepolyvert {
    float s, t, x, y, z;
    unsigned char r, g, b, a;
};
#ifdef DECOMP_COMPARE
// Corner positions of the turning icon, centered on cx and 110 lines down.
#define ICON_LEFT(cx) (cx) * CScreen::m_sWidthScale - halfWidth
#define ICON_RIGHT(cx) (cx) * CScreen::m_sWidthScale + halfWidth
#define ICON_TOP CScreen::m_sHeightScale * 110.0f - halfHeight
#define ICON_BOTTOM CScreen::m_sHeightScale * 110.0f + halfHeight
void CSaveGamePopup::Draw() {
    if (!displayed) return;
    engine->Render();
    if (!sprite) return;
    float frame = (float)unknown_14++;
    if (unknown_14 > 32) unknown_14 = 0;
    // Preserve the double scale and the original rounding before the trig calls.
    float angle = frame * 0.19039955476301776;
    float widthScale = CScreen::m_sWidthScale;
    float halfWidth = widthScale * (cosf(angle) * 16.0f);
    sinf(angle);
    float halfHeight = CScreen::m_sHeightScale * 16.0f;
    float center = CScreen::m_sVideoMode == 0 ? 95.0f : 75.0f;
    _spritepolyvert left[4] = {
        {0.0f, 0.0f, ICON_LEFT(center), ICON_TOP, 1.0f, 128, 128, 128, 255},
        {1.0f, 0.0f, ICON_RIGHT(center), ICON_TOP, 1.0f, 128, 128, 128, 255},
        {1.0f, 1.0f, ICON_RIGHT(center), ICON_BOTTOM, 1.0f, 128, 128, 128, 255},
        {0.0f, 1.0f, ICON_LEFT(center), ICON_BOTTOM, 1.0f, 128, 128, 128, 255},
    };
    _spritepolyvert right[4] = {
        {0.0f, 0.0f, ICON_LEFT(640.0f - center - 5.0f), ICON_TOP, 1.0f, 128, 128, 128, 255},
        {1.0f, 0.0f, ICON_RIGHT(640.0f - center - 5.0f), ICON_TOP, 1.0f, 128, 128, 128, 255},
        {1.0f, 1.0f, ICON_RIGHT(640.0f - center - 5.0f), ICON_BOTTOM, 1.0f, 128, 128, 128, 255},
        {0.0f, 1.0f, ICON_LEFT(640.0f - center - 5.0f), ICON_BOTTOM, 1.0f, 128, 128, 128, 255},
    };
    sprite->DrawPoly(left, 4, (CSprite::EPolyPrimType)5);
    sprite->DrawPoly(right, 4, (CSprite::EPolyPrimType)5);
}
#endif
