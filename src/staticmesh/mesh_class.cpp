// AI-assisted GR8E69 reconstruction. See docs/research/static-mesh-init.md.
#include "profile.h"
#include "StaticMeshShapes.h"

extern CScreen *g_pScreen;
extern bool ready __asm__("bReady.5256");
void CStaticMesh::InitClass(CScreen *screen) {
    if (!ready) {
        g_pScreen = screen;
    }
    g_animShapesMap.clear();
}
