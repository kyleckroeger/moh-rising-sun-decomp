// AI-assisted reconstruction from GR8E69. See docs/LightVolumes.md.
#include "LightVisitor.h"

void CLight::DestroyByPropertyID(unsigned int id) {
    CDestroyByID visitor(id);
    do {
        visitor.Reset();
        g_scene.VisitAllLights(visitor);
    } while (visitor.Found());
}
