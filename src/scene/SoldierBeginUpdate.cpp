// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneObjects.h"
#include "Camera.h"
#include "CameraShake.h"
#include "CharacterShadow.h"
#include "GameSettings.h"
#include "MathFun.h"
#include "Weapon.h"
#include "EAGLTransform.h"
#include "../game-containers/EALAResource.h"

extern int g_bHulkArms;

namespace EALA {
namespace Character {
class Choreographer {
  public:
    void Enable(Skeleton::Partition *);
    void Disable(Skeleton::Partition *);
    void SetState(const char *, EALA::Task *, float, const Skeleton::Partition *);
};
}
}

// Views of the skeleton's bound animation data. See CharacterSkeleton.h.
struct ArmJointTable {
    struct Joint {
        unsigned char unknown_00[12];
        int parent;
        unsigned char unknown_10[112 - 16];
    };
    unsigned char unknown_00[8];
    int count;
    int unknown_0c;
    Joint entries[0];
};
struct ArmJointData {
    unsigned char unknown_00[12];
    ArmJointTable *joints;
    ArmJointTable *GetJoints() const { return joints; }
};

struct ArmSkeleton {
    EALA::Resource::Pointer<ArmJointData> data;
    unsigned char partition[0x30];
    EAGL::Transform *matrices;
    ArmJointTable *GetTable() const { return data.IsValid() ? data->GetJoints() : 0; }
};

struct JointRow {
    float x, y, z, w;
};
struct JointMatrix {
    JointRow row[4];
};
// Inferred: a row as three floats; the original addresses the row before indexing it.
static inline float *RowP(JointMatrix &m, int i) { return &m.row[i].x; }
class SoldierChoreographerClient {
  public:
    virtual void MoveTo(const COORD3 &, float);
    virtual EALA::Character::Skeleton *GetSkeleton();
};

static inline unsigned char IsAnimationDone(int state) { return state == 1; }

void CSoldierObject::BeginUpdate(float dt) {
    CAnimObject *anim = (CAnimObject *)this;
    float elapsed = dt * (1.0f / 60.0f);
    if (aiObject && ((CAIObject *)aiObject)->locomotion.teleportPending) {
        anim->SetAttached(false);
        ((IMovingSceneNode *)this)->SetPosition(((CAIObject *)aiObject)->locomotion.teleportPosition);
        ((CAIObject *)aiObject)->locomotion.teleportPending = 0;
    }
    anim->BeginUpdate(dt);
    ((CCharacterShadow *)shadowStorage)->Update(dt);
    ((CAIObjectInterface *)aiObject)->PreUpdate();
    if (weapons[currentWeaponSlot]) {
        weapons[currentWeaponSlot]->Update(dt, false);
        otherWeapon->Update(dt, false);
    }
    CObjectFadeManager *fade = (CObjectFadeManager *)fadeStorage;
    fade->Update(elapsed);
    if (fade->AreFading())
        anim->velocity.Zero();
    if (!(hitTimer <= 0.0f))
        hitTimer -= elapsed;
    else if (!(hitTimer >= 0.0f)) {
        hitTimer = 0.0f;
        hitCount = 0;
    }
    if (!IsAnimationDone(anim->stateDone) || (lipsynchEnabled && lipsyncBlendWeight == 0.0f)) {
        lipsynchEnabled = 0;
        ((EALA::Character::Choreographer *)anim->choreographer)->Disable((EALA::Character::Skeleton::Partition *)m_partitionLipsynch);
    } else if (!lipsynchEnabled && lipsyncBlendWeight != 0.0f) {
        lipsynchEnabled = 1;
        ((EALA::Character::Choreographer *)anim->choreographer)->SetState("lipsynch:normal", 0, 0.25f, (EALA::Character::Skeleton::Partition *)m_partitionLipsynch);
        ((EALA::Character::Choreographer *)anim->choreographer)->Enable((EALA::Character::Skeleton::Partition *)m_partitionLipsynch);
    }
    if (headTrackPlayer) {
        CVector3 target, position, right, forward;
        ((ISceneNode *)this)->GetPosition(position);
        ((ISceneNode *)this)->GetRightward(right);
        ((ISceneNode *)this)->GetForward(forward);
        ((CCamera *)&g_scene.GetPlayer(0)->clip)->GetPosition(target);
        float pan = MathFunGetPanAngleDiffNoRoll(&position, &target, &right);
        *(int *)(headTrackModifier + 0x10) = (pan > 0.69813114f || !(pan >= -0.69813114f)) ? 1 : 0;
    }
    if (g_bHulkArms || g_cheats.hugeArms) {
        static int rArmJoint = -1, lArmJoint = -1;
        static int modJoints[32];
        static int numJoints = -1;
        if (numJoints < 0) {
            SoldierChoreographerClient *client = (SoldierChoreographerClient *)((char *)this + 0x38);
            EALA::Character::Skeleton *skeleton = client->GetSkeleton();
            rArmJoint = skeleton->FindJoint("JO_shoulder_R");
            lArmJoint = skeleton->FindJoint("JO_shoulder_L");
            ArmJointTable *table = ((ArmSkeleton *)skeleton)->GetTable();
            ArmJointTable::Joint *joints = table->entries;
            int count = table->count;
            for (int i = 0; i < count; ++i) {
                int parent = i;
                while (parent >= 0 && parent != rArmJoint && parent != lArmJoint)
                    parent = joints[parent].parent;
                if (parent >= 0)
                    modJoints[++numJoints] = i;
            }
        }
        ArmSkeleton *current = (ArmSkeleton *)anim->skeleton;
        JointMatrix *matrices = (JointMatrix *)current->matrices;
        // The original stores the last occupied index and stops before that index.
        for (int j = 0; j < numJoints; ++j) {
            RowP(matrices[modJoints[j]], 1)[0] *= 2.5f;
            RowP(matrices[modJoints[j]], 1)[1] *= 2.5f;
            RowP(matrices[modJoints[j]], 1)[2] *= 2.5f;
            RowP(matrices[modJoints[j]], 2)[0] *= 2.5f;
            RowP(matrices[modJoints[j]], 2)[1] *= 2.5f;
            RowP(matrices[modJoints[j]], 2)[2] *= 2.5f;
        }
    }
}
