#include "DrawContextQueues.h"

// File statics of the original, whose storage is not reconstructed.
extern EAGL::GeoPrimState sGeoPrimState;
extern EAGL::DrawArray sDrawArray;
extern EAGL::GeoPrim sGeoPrim;
extern char sVertices[], sVertColors[], sParamBlock[];
extern int initialized;

static inline void Rebuild(EAGL::GeoPrimState &state) {
    state.~GeoPrimState();
    new (&state) EAGL::GeoPrimState;
}

static inline void Rebuild(EAGL::DrawArray &array) {
    array.~DrawArray();
    new (&array) EAGL::DrawArray;
}

void CDrawContextEAGL::ShutdownClass() {
    bool found;
    sGeoPrim.renderMethod = rm_SingleDrawGouraud;
    sGeoPrim.field04 = 0;
    sGeoPrim.field14 = EAGL::DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpModelViewMatrix", found);
    sGeoPrim.field10 = 1;
    Rebuild(sGeoPrimState);
    Rebuild(sDrawArray);
    initialized = 0;
}

void CDrawContextEAGL::ClearZBuffer() {
    viewPort->ClearViewPort((EAGL::ClearFlags)2);
}

bool CDrawContextEAGL::IsSphereInView(const CVector3 &center, float radius) {
    return viewPort->IsSphereInView(*(const COORD3 *)&center, radius);
}
