// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "GlareManager.h"

unsigned int CGlare::IsDrawEnabled() const {
    return drawEnabled;
}
void CGlare::SetPosition(const CVector3 &point) {
    position = point;
}
