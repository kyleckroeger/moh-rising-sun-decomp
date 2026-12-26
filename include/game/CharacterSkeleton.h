#ifndef GAME_CHARACTER_SKELETON_H
#define GAME_CHARACTER_SKELETON_H
// AI-assisted reconstruction of EALA::Character::Skeleton; see docs/Animation.md. The first word is the
// resource pointer the symbol Bind__...Pointer1Z...SkeletonData takes. Member names are inferred.
#ifndef CHARACTER_SKELETON_COPY // Skeleton.cpp's copy of Partition's destructor and class table is the one that the linker kept.
#pragma interface
#endif
#include "CharacterSkeletonData.h"
namespace EALA {
namespace Character {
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
    EAGLAnim::Skeleton *GetAnimSkeleton() const { return data.IsValid() ? data->GetAnimSkeleton() : 0; }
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
