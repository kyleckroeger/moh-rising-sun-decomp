// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterSkeleton.h"
#include "EAGLAnim/Skeleton.h"

namespace EALA {
namespace Character {

// The file-local buffer in SkeletonData.cpp spans 69 transforms.
extern EAGL::Transform skinningMatrices[69]
    __asm__("_50_GLOBAL_.N.source_Character_SkeletonData.cppoRaaaa.g_pSkinningMatrices");

void SkeletonData::PrepForSkinning(EAGL::Transform *matrices) {
    skeleton->PoseGlobalToSkin(matrices, skinningMatrices, 0);
}

} // namespace Character
} // namespace EALA
