// AI-assisted reconstruction of EALA::Character::SkeletonData; see docs/Animation.md. Member names are inferred.
#ifndef GAME_CHARACTER_SKELETON_DATA_H
#define GAME_CHARACTER_SKELETON_DATA_H
#pragma interface
#include "profile.h"
#include <map>
#include <string>
#include <vector>
#include "EAGLTransform.h"
#include "EAGLAnim/AnimCore.h"
#include "EAGLLoader.h"
typedef _STL::string CharacterString;
namespace EAGLAnim {
class Skeleton;
}
namespace EALA {
namespace Character {
class SkeletonData : public Resource {
  public:
    static Resource::Pointer<SkeletonData> Alloc(const char *);
    SkeletonData(const char *name);
    virtual ~SkeletonData();
    static void Shutdown();
    Pointer<EAGLLoader> file;     // +8
    EAGLAnim::Skeleton *skeleton; // +12
    EAGLAnim::BoneMask mask;      // +16, copied to the whole-body partition on Bind.
    // The constructor leaves the two words untouched. Remapping supplies both.
    struct AttachPoint {
        AttachPoint() {}
        int index;
        int parent;
    };
    struct Compare : public _STL::binary_function<CharacterString, CharacterString, bool> {
        bool operator()(const CharacterString &a, const CharacterString &b) const {
            return a.compare(b) < 0;
        }
    };
    typedef _STL::map<CharacterString, AttachPoint, Compare> AttachMap;
    typedef _STL::map<CharacterString, int, Compare> JointMap;
    AttachMap attachMap;        // +48
    JointMap jointMap;          // +64
    _STL::vector<int> excluded; // +80
    EAGLAnim::Skeleton *GetAnimSkeleton() const { return skeleton; } // Inferred accessor.
    int GetBoneCount() const;
    int FindAttachPoint(const char *) const;
    void GatherAttachPoints();
    void GatherJoints();
    void GatherBvExcludedJoints();
    void RemapAttachPoint(const CharacterString &, const CharacterString &);
    int FindJoint(const char *) const;
    int FindJoint(unsigned int) const;
    bool IsJointBvExcluded(int);
    void PrepForSkinning(EAGL::Transform *);
};
} // namespace Character
} // namespace EALA
#endif
