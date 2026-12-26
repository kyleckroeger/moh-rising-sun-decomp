// AI-assisted reconstruction from GR8E69. No function that uses these strings survives in staticmesh.cpp, but its
// string pool has them between the character headers' and the file's own, so an ordinary inline that was never called
// held them. The constructor of every Moh3_Msh render method's primitive looks up these three variables, so the
// original header probably had one of those; the function here is inferred.
#ifndef GAME_MESH_MATERIAL_VARIABLES_H
#define GAME_MESH_MATERIAL_VARIABLES_H
#include "EAGLDynamicLoader.h"

inline void FindMeshMaterialVariables(void *&modelViewMatrix, void *&viewMatrix, void *&lightSources) {
    bool found;
    modelViewMatrix = EAGL::DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpModelViewMatrix", found);
    viewMatrix = EAGL::DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpViewMatrix", found);
    lightSources = EAGL::DynamicLoader::GetRegisteredVar("g_pMOHLightBlock", found);
}
#endif
