// AI-assisted reconstruction of source/Character/SkeletonData.cpp; see docs/Animation.md.
#include "profile.h"
#include "CRC.h"
#include <map>
#include <string>
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "CharacterSkeleton.h"
#include "StringCRC.h"
#include "EAGLAnim/Skeleton.h"
#include "EAGLDynamicLoader.h"

namespace EALA {
namespace Character {
struct SkeletonCacheCompare : public _STL::binary_function<CharacterString, CharacterString, bool> {
    bool operator()(const CharacterString &a, const CharacterString &b) const { return a < b; }
};
typedef _STL::map<CharacterString, SkeletonData *, SkeletonCacheCompare> SkeletonMap;
} // namespace Character
} // namespace EALA

// The original map's comparator is local to SkeletonData.cpp. Forward to the
// existing STLport instantiations using their full GR8E69 linker names.
typedef _STL::pair<const CharacterString, EALA::Character::SkeletonData *> SkeletonEntry;
typedef _STL::_Rb_tree<CharacterString, SkeletonEntry, _STL::_Select1st<SkeletonEntry>,
                       EALA::Character::SkeletonCacheCompare, _STL::allocator<SkeletonEntry> >
    SkeletonTree;
namespace _STL {
extern void EraseSkeletonNodes(SkeletonTree *, _Rb_tree_node<SkeletonEntry> *) __asm__(
    "_M_erase__Q24_STLt8_Rb_tree5ZQ24_STLt12basic_string3ZcZQ24_STLt11char_traits1ZcZQ24_"
    "STLt9allocator1ZcZQ24_STLt4pair2ZCQ24_STLt12basic_string3ZcZQ24_STLt11char_traits1ZcZQ24_"
    "STLt9allocator1ZcZPQ34EALA9Character12SkeletonDataZQ24_STLt10_Select1st1ZQ24_STLt4pair2ZCQ24_"
    "STLt12basic_string3ZcZQ24_STLt11char_traits1ZcZQ24_"
    "STLt9allocator1ZcZPQ34EALA9Character12SkeletonDataZQ250_GLOBAL_.N.source_Character_SkeletonData."
    "cppoRaaaa7CompareZQ24_STLt9allocator1ZQ24_STLt4pair2ZCQ24_STLt12basic_string3ZcZQ24_STLt11char_"
    "traits1ZcZQ24_STLt9allocator1ZcZPQ34EALA9Character12SkeletonDataPQ24_STLt13_Rb_tree_node1ZQ24_"
    "STLt4pair2ZCQ24_STLt12basic_string3ZcZQ24_STLt11char_traits1ZcZQ24_"
    "STLt9allocator1ZcZPQ34EALA9Character12SkeletonData");
extern pair<SkeletonTree::iterator, bool> InsertSkeletonNode(SkeletonTree *, const SkeletonEntry &) __asm__(
    "insert_unique__Q24_STLt8_Rb_tree5ZQ24_STLt12basic_string3ZcZQ24_STLt11char_traits1ZcZQ24_"
    "STLt9allocator1ZcZQ24_STLt4pair2ZCQ24_STLt12basic_string3ZcZQ24_STLt11char_traits1ZcZQ24_"
    "STLt9allocator1ZcZPQ34EALA9Character12SkeletonDataZQ24_STLt10_Select1st1ZQ24_STLt4pair2ZCQ24_"
    "STLt12basic_string3ZcZQ24_STLt11char_traits1ZcZQ24_"
    "STLt9allocator1ZcZPQ34EALA9Character12SkeletonDataZQ250_GLOBAL_.N.source_Character_SkeletonData."
    "cppoRaaaa7CompareZQ24_STLt9allocator1ZQ24_STLt4pair2ZCQ24_STLt12basic_string3ZcZQ24_STLt11char_"
    "traits1ZcZQ24_STLt9allocator1ZcZPQ34EALA9Character12SkeletonDataRCQ24_STLt4pair2ZCQ24_STLt12basic_"
    "string3ZcZQ24_STLt11char_traits1ZcZQ24_STLt9allocator1ZcZPQ34EALA9Character12SkeletonData");
template <> inline void SkeletonTree::_M_erase(_Rb_tree_node<SkeletonEntry> *root) {
    EraseSkeletonNodes(this, root);
}
template <>
inline pair<SkeletonTree::iterator, bool> SkeletonTree::insert_unique(const SkeletonEntry &item) {
    return InsertSkeletonNode(this, item);
}
} // namespace _STL


namespace EALA {
namespace Character {

// The original kept these in an unnamed namespace, whose name the compiler makes from the file's.
static SkeletonMap cachedData __asm__("_50_GLOBAL_.N.source_Character_SkeletonData.cppoRaaaa.g_mapData");
static int alreadyRegistered __asm__("_50_GLOBAL_.N.source_Character_SkeletonData.cppoRaaaa.alreadyRegistered") = 0;
static EAGL::Transform skinningMatrices[69] __asm__("_50_GLOBAL_.N.source_Character_SkeletonData.cppoRaaaa.g_pSkinningMatrices") __attribute__((aligned(32)));

SkeletonData::SkeletonData(const char *name) : skeleton(0), mask(false) {
    if (!alreadyRegistered) {
        EAGL::DynamicLoader::RegisterVar("EAGLAnimationBuffer", skinningMatrices);
        alreadyRegistered = 1;
    }
    file = EAGLLoader::LoadFromFile(name, true);
    if (!file) {
        file = EAGLLoader::LoadFromFile(name, false);
    }
    if (file.IsValid()) {
        EAGL::DynamicLoader *loader = file->dynamicLoader;
        int index = 0;
        void *value;
        if (loader->GetNextAddr(EAGL::DynamicLoader::SkeletonType, index, value)) {
            skeleton = (EAGLAnim::Skeleton *)value;
            GatherJoints();
            GatherAttachPoints();
            for (unsigned int i = 0; i < GetBoneCount(); ++i) {
                mask.SetBone(i, true);
            }
            loader->Release();
            return;
        }
    }
    file = 0;
}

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

// Attach points this game's models use under other joint names.
void SkeletonData::GatherAttachPoints() {
    RemapAttachPoint(_STL::string("head"), _STL::string("JO_helmet"));
    RemapAttachPoint(_STL::string("VisionCone"), _STL::string("JO_eye_L"));
    RemapAttachPoint(_STL::string("lt_hand"), _STL::string("JO_prop"));
    RemapAttachPoint(_STL::string("rt_hand"), _STL::string("JO_gun"));
}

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

namespace EALA {
namespace Character {

void SkeletonData::PrepForSkinning(EAGL::Transform *matrices) {
    skeleton->PoseGlobalToSkin(matrices, skinningMatrices, 0);
}

} // namespace Character
} // namespace EALA

int EALA::Character::SkeletonData::GetBoneCount() const {
    return skeleton->GetNumBones();
}

namespace EALA {
namespace Character {

void SkeletonData::Shutdown() {
    SkeletonMap::iterator it = cachedData.begin();
    SkeletonMap::iterator end = cachedData.end();
    while (it != end) {
        SkeletonData *data = it->second;
        // The destructor erases its cache entry.
        ++it;
        delete data;
    }
    cachedData.clear();
    if (alreadyRegistered) {
        EAGL::DynamicLoader::UnRegisterVar("EAGLAnimationBuffer");
        alreadyRegistered = 0;
    }
}

Resource::Pointer<SkeletonData> SkeletonData::Alloc(const char *name) {
    SkeletonMap::iterator it = cachedData.find(name);
    if (it != cachedData.end()) {
        return it->second;
    }
    SkeletonData *data = new ("source/Character/SkeletonData.cpp:416") SkeletonData(name);
    if (data) {
        SkeletonMap::value_type entry(name, data);
        if (cachedData.insert(entry).second) {
            return data;
        }
        delete data;
    }
    return 0;
}

void SkeletonData::GatherBvExcludedJoints() {
    const char *names[] = {"JO_gun", "JO_prop"};
    excluded.reserve(2);
    for (int i = 0; i < 2; ++i) {
        int joint = FindJoint(names[i]);
        if (joint > 0) {
            excluded.push_back(joint);
        }
    }
}
} // namespace Character
} // namespace EALA

bool EALA::Character::SkeletonData::IsJointBvExcluded(int joint) {
    for (int i = 0; i < excluded.end() - excluded.begin(); i++) {
        if (joint == excluded[i])
            return true;
    }
    return false;
}
