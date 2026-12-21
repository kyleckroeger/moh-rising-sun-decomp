// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "Compartment.h"
#include "LightCache.h"
#include "EAGLDynamicLoader.h"

extern CScreen *g_pScreen;
// The file-local ready flag retains its compiler-generated symbol.
extern int ready __asm__("bReady.4954");
void CCompartment::InitClass(CScreen *screen) {
    if (!ready) {
        g_pScreen = screen;
        EAGL::DynamicLoader::RegisterVar("Compartment::Lights", &CLightCache::ms_CompartmentLights);
    }
}
