// AI-assisted reconstruction from GR8E69. No function that uses these strings survives in anim_obj.cpp, but its string
// pool has them between the shared headers' and the file's own, so an ordinary inline that was never called held them.
// The constructor of every Moh3_Skin render method's primitive looks up these four variables, so the original header
// probably had one of those; the function here is inferred. MeshMaterialVariables.h is the same for the Moh3_Msh ones.
#ifndef GAME_SKIN_MATERIAL_VARIABLES_H
#define GAME_SKIN_MATERIAL_VARIABLES_H
#include "EAGLDynamicLoader.h"

inline void FindSkinMaterialVariables(void *&skinningMatrices, void *&modelViewMatrix, void *&viewMatrix, void *&lightSources) {
    bool found;
    skinningMatrices = EAGL::DynamicLoader::GetRegisteredVar("EAGLAnimationBuffer", found);
    modelViewMatrix = EAGL::DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpModelViewMatrix", found);
    viewMatrix = EAGL::DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpViewMatrix", found);
    lightSources = EAGL::DynamicLoader::GetRegisteredVar("g_pMOHLightBlock", found);
}
#endif
