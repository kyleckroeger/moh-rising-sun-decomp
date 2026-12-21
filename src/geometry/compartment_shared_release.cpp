// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "Compartment.h"

extern CCompartment g_GlobalCpt;
void CCompartment::UnLoadShared() {
    g_GlobalCpt.DeInit();
}
CCompartment *CCompartment::GetShared() {
    return &g_GlobalCpt;
}
