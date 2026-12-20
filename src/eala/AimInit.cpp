// AI-assisted GR8E69 reconstruction. See docs/Animation.md.
#include "profile.h"
#include "AimModifier.h"
#include <math.h>

namespace EALA {
namespace Character {
static inline void ShiftJointsRight(int *first, int *src, int *dst) {
    do {
        *--dst = *--src;
    } while (first != src);
}
static inline void InsertJoint(dwi::fast_vec<int> &path, int *where, const int &index) {
    int *last = path.end();
    if (where != last) {
        ShiftJointsRight(where, last, last + 1);
    }
    *where = index;
    path.count++;
}

void AimModifier::Init(const EAGLAnim::Skeleton *skeleton, float rate, float angle, int first, int last,
                       int tip) {
    speed = rate;
    limit = angle;
    halfCos = cosf(angle * 0.5f);
    halfSin = sinf(angle * 0.5f);
    firstJoint = first;
    lastJoint = last;
    targetJoint = tip;
    const EAGLAnim::BoneData *bones = skeleton->GetBoneData();
    int bone = targetJoint;
    path.UseBuffer(pathStorage, 24);
    int *start = path.end();
    while (bone >= 0) {
        InsertJoint(path, start, bone);
        bone = bones[bone].mParentIdx;
    }

    dwi::fast_vec<int> indices;
    int storage[24];
    indices.UseBuffer(storage, 24);
    bone = lastJoint;
    while (bone != firstJoint) {
        indices.push_back(bone);
        bone = bones[bone].mParentIdx;
    }
    indices.push_back(firstJoint);
    joints.clear();
    joints.UseBuffer(jointStorage, 8);
    for (int i = 0; i < indices.size(); i++) {
        COORD4 rotation;
        rotation.x = rotation.y = rotation.z = 0.0f;
        rotation.w = 1.0f;
        Joint item;
        item.index = indices[i];
        item.rotation = rotation;
        joints.push_back(item);
    }
}
} // namespace Character
} // namespace EALA
