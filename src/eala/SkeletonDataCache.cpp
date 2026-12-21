// AI-assisted GR8E69 reconstruction. See docs/Animation.md.
#include "profile.h"
#include "SkeletonCache.h"
#include "EAGLDynamicLoader.h"

extern "C" void *DWI_alloc(const char *, unsigned int, unsigned int);
inline void *operator new(unsigned int size, const char *label) {
    return DWI_alloc(label, size, 1024);
}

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
// This file and the constructor share the registration string.
namespace {
extern const char animationBuffer[];
static const char gun[] __attribute__((section(".rodata.gun"), aligned(4))) = "JO_gun";
static const char prop[] __attribute__((section(".rodata.prop"), aligned(4))) = "JO_prop";

} // namespace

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
        EAGL::DynamicLoader::UnRegisterVar(animationBuffer);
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
    const char *names[] = {gun, prop};
    excluded.reserve(2);
    for (int i = 0; i < 2; ++i) {
        int joint = FindJoint(names[i]);
        if (joint > 0) {
            excluded.push_back(joint);
        }
    }
}
namespace {
const char animationBuffer[] __attribute__((section(".rodata.buffer"), aligned(4))) = "EAGLAnimationBuffer";
} // namespace
} // namespace Character
} // namespace EALA
