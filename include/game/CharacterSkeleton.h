#ifndef GAME_CHARACTER_SKELETON_H
#define GAME_CHARACTER_SKELETON_H
// AI-assisted scoped view of EALA::Character::Skeleton; see docs/Animation.md. The first word is the
// resource pointer the symbol Bind__...Pointer1Z...SkeletonData takes. Member names are inferred.
#pragma interface
#include "profile.h"
#include <map>
#include <string>
#include <vector>
#include "EAGLTransform.h"
#include "EAGLAnim/AnimCore.h"
#include "../game-containers/EALAResource.h"
typedef _STL::string CharacterString;
namespace EAGL { class DynamicLoader; }
namespace EAGLAnim {
class Skeleton;
}
namespace EALA {
class EAGLLoader : public Resource {
  public:
    static Pointer<EAGLLoader> LoadFromFile(const char *name, bool flag);
    static Pointer<EAGLLoader> LoadFromMemory(void *data, unsigned int size, const char *name);
    EAGL::DynamicLoader *dynamicLoader; // +8
};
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
class Skeleton {
  public:
    class Partition {
      public:
        Partition();
        virtual ~Partition() {}
        void Initialize(const Skeleton *, int, bool);
        bool Initialized() const;
        Partition &operator+=(const char *);
        Partition operator~() const;
        int operator==(const Partition &) const;
        static const Partition *GetCurrent();
        static void SetCurrent(const Partition *);
        void SetMask(const EAGLAnim::BoneMask &);
        const EAGLAnim::BoneMask *GetMask() const;

        Resource::Pointer<SkeletonData> data; // +0
        EAGLAnim::BoneMask mask;             // +4
        int field_24;                        // +36, primary sort key in the context map.
        bool field_28;                       // +40, tested by Choreographer::SetState.
    };
    Skeleton();
    virtual ~Skeleton();
    void Bind(Resource::Pointer<SkeletonData>);
    EAGL::Transform *FindAttachPoint(const char *);
    void SetStillPose(const Partition *);
    void GetBoundingVolume(COORD3 &, COORD3 &) const;
    Resource::Pointer<SkeletonData> data; // +0
    Partition wholeBody;                  // +4
    EAGL::Transform *matrices;            // +52
    unsigned int boneCount;               // +56
    EAGLAnim::Skeleton *GetAnimSkeleton() const { return data.IsValid() ? data->skeleton : 0; }
    bool HasData() const { return data.IsValid(); }
    int FindJoint(const char *) const;
    int FindJoint(unsigned int) const;
    bool IsJointBvExcluded(int) const;
    void PrepForSkinning();
    // Only the type name is recovered; the values are what GetJointIndex tests.
    enum TYPE_JOINT { TYPE_JOINT_0 = 0, TYPE_JOINT_1 = 1 };
    int GetJointIndex(TYPE_JOINT) const;
    void GetStillPose(float *);
    void StorePose(float *);

  private:
    // The allocation starts with an eight-byte header. Only its first word is observed.
    static void FreeMatrices(EAGL::Transform *matrices) {
        if (matrices) {
            unsigned int *header = (unsigned int *)matrices - 2;
            EAGLInternal::EAGLFree(header, header[0] * sizeof(*matrices) + 8);
        }
    }
};
typedef char SkeletonDataSizeCheck[sizeof(SkeletonData) == 96 ? 1 : -1];
typedef char PartitionSizeCheck[sizeof(Skeleton::Partition) == 48 ? 1 : -1];
typedef char SkeletonSizeCheck[sizeof(Skeleton) == 64 ? 1 : -1];
}
}
#endif
