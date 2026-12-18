// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterSkeleton.h"
#include "EAGLAnim/Skeleton.h"
#include "EAGLDynamicLoader.h"

namespace EALA {
namespace Character {

// The file-local buffer in SkeletonData.cpp spans 69 transforms.
extern EAGL::Transform skinningMatrices[69]
    __asm__("_50_GLOBAL_.N.source_Character_SkeletonData.cppoRaaaa.g_pSkinningMatrices");

extern int alreadyRegistered __asm__("_50_GLOBAL_.N.source_Character_SkeletonData.cppoRaaaa.alreadyRegistered");

SkeletonData::SkeletonData(const char *name) : skeleton(0), mask(false) {
    if (!alreadyRegistered) {
        EAGL::DynamicLoader::RegisterVar("EAGLAnimationBuffer", skinningMatrices);
        alreadyRegistered = 1;
    }
    file = EAGLLoader::LoadFromFile(name, true);
    if (!file)
        file = EAGLLoader::LoadFromFile(name, false);
    if (file.IsValid()) {
        EAGL::DynamicLoader *loader = file->dynamicLoader;
        int index = 0;
        void *value;
        if (loader->GetNextAddr(EAGL::DynamicLoader::SkeletonType, index, value)) {
            skeleton = (EAGLAnim::Skeleton *)value;
            GatherJoints();
            GatherAttachPoints();
            for (unsigned int i = 0; i < GetBoneCount(); ++i)
                mask.SetBone(i, true);
            loader->Release();
            return;
        }
    }
    file = 0;
}

// Cache iteration and erase use the node layout only. The file-local
// comparator type remains unknown outside SkeletonData.cpp.
typedef _STL::map<CharacterString, SkeletonData *> SkeletonMap;
extern SkeletonMap cachedData __asm__("_50_GLOBAL_.N.source_Character_SkeletonData.cppoRaaaa.g_mapData");

SkeletonData::~SkeletonData() {
    {
        SkeletonMap::iterator it = cachedData.begin();
        SkeletonMap::iterator end = cachedData.end();
        for (; it != end; ++it) {
            if (it->second == this) {
                cachedData.erase(it);
                break;
            }
        }
    }
    file = 0;
}

} // namespace Character
} // namespace EALA
