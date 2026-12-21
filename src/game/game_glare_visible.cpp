// AI-assisted partial GR8E69 reconstruction. See docs/Rendering.md.
#ifdef DECOMP_COMPARE
#include "GlareManager.h"

#include "EAGLMaterial.h"
#include "EAGLViewPort.h"

// The call site clears the CR1 argument bit before the original memset call.
extern "C" void *clearPosition(void *, int, unsigned int, ...) __asm__("memset");
struct GlarePosition {
    COORD3 value;
    GlarePosition() { clearPosition(this, 0, sizeof(*this)); }
};
static inline void Copy(COORD3 &out, const CVector3 &position) {
    out.x = position.x;
    out.y = position.y;
    out.z = position.z;
}
int CGlare::IsVisible(CDrawContext &) const {
    EAGL::ViewPort *view = EAGL::Device::Get()->GetCurrentRenderContext()->GetCurrentViewPort();
    COORD3 center;
    GlarePosition point;
    Copy(point.value, position);
    center = point.value;
    return view->IsSphereInView(center, resource->resource->records->sphereRadius->real);
}

#endif
