// AI-assisted reconstruction of source/Character/SkeletonData.cpp; see docs/Animation.md.
#pragma implementation "CharacterSkeletonData.h"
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

namespace {
struct Compare : public _STL::binary_function<_STL::string, _STL::string, bool> {
    bool operator()(const _STL::string &a, const _STL::string &b) const {
        return a < b;
    }
};
typedef _STL::map<_STL::string, EALA::Character::SkeletonData *, Compare> SkeletonMap;

static SkeletonMap g_mapData;
static int alreadyRegistered = 0;
static MATRIX4 g_pSkinningMatrices[69] __attribute__((aligned(32)));
} // namespace

namespace EALA {
namespace Character {

SkeletonData::SkeletonData(const char *name) : skeleton(0), mask(false) {
    if (!alreadyRegistered) {
        EAGL::DynamicLoader::RegisterVar("EAGLAnimationBuffer", g_pSkinningMatrices);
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
        SkeletonMap::iterator it = g_mapData.begin();
        SkeletonMap::iterator end = g_mapData.end();
        for (; it != end; ++it) {
            if (it->second == this) {
                g_mapData.erase(it);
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
    skeleton->PoseGlobalToSkin(matrices, (EAGL::Transform *)g_pSkinningMatrices, 0);
}

} // namespace Character
} // namespace EALA

int EALA::Character::SkeletonData::GetBoneCount() const {
    return skeleton->GetNumBones();
}

namespace EALA {
namespace Character {

void SkeletonData::Shutdown() {
    SkeletonMap::iterator it = g_mapData.begin();
    SkeletonMap::iterator end = g_mapData.end();
    while (it != end) {
        SkeletonData *data = it->second;
        // The destructor erases its cache entry.
        ++it;
        delete data;
    }
    g_mapData.clear();
    if (alreadyRegistered) {
        EAGL::DynamicLoader::UnRegisterVar("EAGLAnimationBuffer");
        alreadyRegistered = 0;
    }
}

Resource::Pointer<SkeletonData> SkeletonData::Alloc(const char *name) {
    SkeletonMap::iterator it = g_mapData.find(name);
    if (it != g_mapData.end()) {
        return it->second;
    }
    SkeletonData *data = new ("source/Character/SkeletonData.cpp:416") SkeletonData(name);
    if (data) {
        SkeletonMap::value_type entry(name, data);
        if (g_mapData.insert(entry).second) {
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
