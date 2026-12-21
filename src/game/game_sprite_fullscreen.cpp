// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "SpriteDraw.h"
#include <math.h>
bool IsQuadFullScreen(COORD4 *positions) {
    // The first three tests reject values >= epsilon. The last accepts only values below it.
    if (!(fabs(positions[0].x) >= 0.0001) && !(fabs(positions[0].y) >= 0.0001) &&
        !(fabs(positions[2].x - (int)CScreen::m_sWidth) >= 0.0001) &&
        fabs(positions[2].y - CScreen::m_sHeight) < 0.0001) {
        return true;
    }
    return false;
}
