// AI-assisted reconstruction of SkeletonData's name lookups; see docs/Animation.md.
#include "profile.h"
#include "CharacterSkeleton.h"
#include <map>
#include <string>
unsigned int GetStringCRC(const char *);
namespace EALA {
namespace Character {

int SkeletonData::FindJoint(unsigned int crc) const {
    JointMap::const_iterator it;
    for (it = jointMap.begin(); it != jointMap.end(); ++it) {
        if (GetStringCRC((*it).first.c_str()) == crc)
            return (*it).second;
    }
    return -1;
}
int SkeletonData::FindJoint(const char *name) const {
    JointMap::const_iterator it = jointMap.find(_STL::string(name));
    if (it != jointMap.end())
        return (*it).second;
    return -1;
}
int SkeletonData::FindAttachPoint(const char *name) const {
    AttachMap::const_iterator it = attachMap.find(_STL::string(name));
    if (it != attachMap.end())
        return (*it).second.index;
    return -1;
}
}
}
