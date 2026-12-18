// AI-assisted reconstruction of the skeleton data's bounding-volume exclusion test; see docs/Animation.md.
#include "CharacterSkeleton.h"
using namespace EALA::Character;
bool SkeletonData::IsJointBvExcluded(int joint) {
    for (int i = 0; i < excluded.end() - excluded.begin(); i++) {
        if (joint == excluded[i])
            return true;
    }
    return false;
}
