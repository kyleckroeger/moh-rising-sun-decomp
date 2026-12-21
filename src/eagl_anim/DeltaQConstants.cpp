// AI-assisted GR8E69 reconstruction. See docs/Animation.md.
#include "EAGLAnim/DeltaQFast.h"
#include "EAGLAnim/DeltaQ.h"
namespace EAGLAnim {
// Each range contains a minimum and span per component, both unsigned shorts.
// Only complete bins are rounded to an even byte boundary.
template <int Dimensions, class Channel> static inline unsigned char *ConstIndices(Channel *map) {
    unsigned char *ranges = reinterpret_cast<unsigned char *>(map) + 18;
    unsigned char *bins = ranges + map->mNumBones * (2 * sizeof(unsigned short) * Dimensions);
    unsigned int length = 1U << map->mBinLengthPower;
    unsigned int full = map->mNumKeys / length;
    int leftover = map->mNumKeys - full * length;
    unsigned char *indices = bins + AlignSize2(map->mNumBones * (6 + 3 * (length - 1))) * full;
    if (leftover > 0) {
        indices += map->mNumBones * (6 + 3 * (leftover - 1));
    }
    return indices;
}
template <int Dimensions, class Channel> static inline unsigned char *ConstPhysical(Channel *map) {
    unsigned char *data = ConstIndices<Dimensions>(map) + map->mNumConstBones;
    return reinterpret_cast<unsigned char *>(AlignSize2(reinterpret_cast<unsigned int>(data)));
}
unsigned char *DeltaQFast::GetConstBoneIdx() {
    return ConstIndices<4>(this);
}
DeltaQFastPhysical *DeltaQFast::GetConstPhysical() {
    return reinterpret_cast<DeltaQFastPhysical *>(ConstPhysical<4>(this));
}
unsigned char *DeltaQ::GetConstBoneIdx() {
    return ConstIndices<3>(this);
}
DeltaQPhysical *DeltaQ::GetConstPhysical() {
    return reinterpret_cast<DeltaQPhysical *>(ConstPhysical<3>(this));
}
} // namespace EAGLAnim
