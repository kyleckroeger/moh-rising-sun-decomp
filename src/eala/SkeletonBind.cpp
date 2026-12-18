// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "EAGLAnim/Skeleton.h"
#include "CharacterTasks.h"

namespace EALA {
namespace Character {

void Skeleton::Bind(Resource::Pointer<SkeletonData> resource) {
    data = resource;
    FreeMatrices(matrices);
    int count = resource->skeleton->GetNumBones();
    boneCount = count;
    unsigned int *header = (unsigned int *)EAGLInternal::EAGLMalloc(count * sizeof(*matrices) + 8, 0);
    EAGL::Transform *array = (EAGL::Transform *)(header + 2);
    ((unsigned int *)array)[-2] = count;
    matrices = array;
    SetStillPose(0);
    wholeBody.Initialize(this, 0, false);
    wholeBody.SetMask(data->mask);
}

EAGL::Transform *Skeleton::FindAttachPoint(const char *name) {
    if (!data)
        return 0;
    int index = data->FindAttachPoint(name);
    if (index < 0) {
        index = data->FindJoint(name);
        if (index < 0)
            return 0;
    }
    return matrices + index;
}

} // namespace Character
} // namespace EALA
