// AI-assisted reconstruction from GR8E69. The compartment counterpart of MeshMaterialVariables.h: compartment.cpp's
// string pool has gpViewMatrix between the shared headers' strings and the file's own, though no function that survives
// uses it, so an ordinary inline that was never called held it. The constructor of every Moh3_Cpt render method's
// primitive looks up these three variables, so the original header probably had one of those; the function here is
// inferred.
#ifndef GAME_COMPARTMENT_MATERIAL_VARIABLES_H
#define GAME_COMPARTMENT_MATERIAL_VARIABLES_H
#include "EAGLDynamicLoader.h"

inline void FindCompartmentMaterialVariables(void *&modelViewMatrix, void *&viewMatrix, void *&lights) {
    bool found;
    modelViewMatrix = EAGL::DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpModelViewMatrix", found);
    viewMatrix = EAGL::DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpViewMatrix", found);
    lights = EAGL::DynamicLoader::GetRegisteredVar("Compartment::Lights", found);
}
#endif
