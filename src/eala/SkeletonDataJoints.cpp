// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterSkeleton.h"
#include "EAGLAnim/Skeleton.h"
#include "EAGLDynamicLoader.h"

namespace EALA {
namespace Character {

void SkeletonData::RemapAttachPoint(const CharacterString &name, const CharacterString &joint) {
    if (attachMap.find(name) != attachMap.end())
        return;
    JointMap::iterator it = jointMap.find(joint);
    if (it != jointMap.end()) {
        AttachPoint point;
        point.index = it->second;
        // The bone array directly follows the sixteen-byte skeleton header.
        point.parent = reinterpret_cast<const EAGLAnim::BoneData *>(skeleton + 1)[point.index].mParentIdx;
        attachMap[name] = point;
    }
}

void SkeletonData::GatherJoints() {
    EAGL::DynamicLoader *loader = file->dynamicLoader;
    int index = 0;
    EAGL::DynamicLoader::Symbol symbol;
    for (;;) {
        if (!loader->GetNextSymbol(EAGL::DynamicLoader::BoneType, index, symbol))
            goto done;
        const char *name = symbol.name + strlen(symbol.name);
        while (name >= symbol.name && *name != '.')
            --name;
        CharacterString joint(name + 1);
        void *value;
        loader->GetAddr(EAGL::DynamicLoader::BoneType, symbol.name, value);
        int bone = *(int *)value;
        jointMap[joint] = bone;
    }
done:
    GatherBvExcludedJoints();
}

} // namespace Character
} // namespace EALA
