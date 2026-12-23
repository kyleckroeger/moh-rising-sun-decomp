// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SoldierInitialize.h"
#include "Capsule.h"

using namespace SoldierSetup;

extern int g_bInMultiplayerMode;
class CWeaponFactory {
  public:
    CWeapon *CreateWeapon(int, ISceneNode *, int);
};
extern CWeaponFactory g_WeaponFactory;

static const char nameGun[] __attribute__((section(".rodata.name_gun"), aligned(4))) = { 'J', 'O', '_', 'g', 'u', 'n', 0 };
static const char nameProp[] __attribute__((section(".rodata.name_prop"), aligned(4))) = { 'J', 'O', '_', 'p', 'r', 'o', 'p', 0 };

static inline void ResetExpression(CSoldierObject *soldier) {
    soldier->expression.currentTime = soldier->expression.pendingTime = 0.0f;
    soldier->expression.currentRate = soldier->expression.pendingRate = 0.0f;
    soldier->SetExpression((EExpressionType)4, 1.0f);
}

void CSoldierObject::Init() {
    CAnimObject *anim = (CAnimObject *)this;
    anim->Init();
    anim->groundCheck = 1;
    field_f74 = -1;
    expression.current = expression.pending = -1;
    expression.currentBlend = expression.pendingBlend = 0.0f;
    ResetExpression(this);
    int choice = rand() % 100;
    if (choice < 50)
        jaw.SetMotionType((EJawType)5);
    else
        jaw.SetMotionType((EJawType)6);
    SetBlink(1);
    choice = rand() % 100;
    if (choice < 25)
        field_10e8 = 13;
    else if (choice < 50)
        field_10e8 = 6;
    else if (choice < 75)
        field_10e8 = 7;
    else
        field_10e8 = 5;
    faceAnimationPending = 0;
    ((ISceneNode *)this)->SetCollisionId((EClsnId)2);
    canBePushed = 1;
    currentWeaponSlot = 0;
    memset(attachSlots, 0, sizeof(attachSlots));
    memset(weapons, 0, sizeof(CWeapon *) * 4);
    if (g_bInMultiplayerMode) {
        static float STAND_HEIGHT = 0.5f;
        CVolCapsule *capsule = new CVolCapsule;
        anim->localVolumeType0 = capsule;
        capsule->SetRadius(0.4f);
        capsule->line = CLine3(CVector3(0.0f, 0.0f, -0.5f), CVector3(0.0f, 0.0f, STAND_HEIGHT));
        anim->worldVolumeType0 = new CVolCapsule;
    } else {
        CAnimatedVolume *volume = new CAnimatedVolume;
        volume->SetRadius(1.2f);
        SetCenter(*volume, CVector3(0.0f, 0.0f, 0.9f));
        volume->unknown_30 = anim;
        anim->animatedVolume = volume;
        anim->localVolumeType0 = volume;
        anim->worldVolumeType0 = new CAnimatedVolume;
    }
    CVolSphere &lowerSphere = *(CVolSphere *)localVolumeType1;
    CVolSphere &upperSphere = *(CVolSphere *)localVolumeType2;
    lowerSphere.radius = 0.3f;
    SetCenter(lowerSphere, CVector3(0.0f, 0.0f, 0.3f));
    upperSphere.radius = 1.0f;
    SetCenter(upperSphere, CVector3(0.0f, 0.0f, 0.9f));
    CVolBox *box = (CVolBox *)AllocateBoxVolume();
    box->SetBasis(CVector3(1.0f, 0.0f, 0.0f), CVector3(0.0f, 1.0f, 0.0f), CVector3(0.0f, 0.0f, 1.0f));
    box->SetWidth(0.75f);
    box->halfDepth = 0.3f;
    SetFullHeight(*box, 1.6f);
    box->SetCenter(CVector3(0.0f, 0.0f, box->halfHeight));
    anim->localVolumeType3 = box;
    anim->worldVolumeType3 = (CVolBox *)AllocateBoxVolume();
    {
        ISceneNode *node = (ISceneNode *)this;
        CVector3 right, front, up, origin;
        node->GetRightward(right);
        node->GetForward(front);
        node->GetUpward(up);
        CMatrix &matrix = defaultEmitterMatrix;
        matrix.SetRight(right);
        matrix.SetFront(front);
        matrix.SetUp(up);
        node->GetPosition(origin);
        right *= upperTranslation.x;
        front *= upperTranslation.y;
        up *= upperTranslation.z;
        origin += right;
        origin += front;
        origin += up;
        matrix.SetPos(origin);
    }
    emitterActive = 0;
    voiceHandle = -1;
    helmetDamageScale = 0.75f;
    field_1054 = 1;
    helmetChance = 40;
    CCharacterShadow *shadow = (CCharacterShadow *)shadowStorage;
    shadow->SetShadowCaster(anim);
    shadow->scale = 1.0f;
    headTrackPlayer = 0;
    field_1078 = 0;
    field_107c = 0;
    nonVisDestructDisabled = 0;
    field_338 = 0;
    mmgFired = 0;
    mountedGun = 0;
    otherWeapon = g_WeaponFactory.CreateWeapon(0x2767fdd3, (ISceneNode *)this, 999);
    hitTimer = 0.0f;
    hitCount = 0;
    headTransState = 0;
    field_1110.Zero();
    const Skeleton *skeleton = ((WeaponAnimOwner *)((char *)this + 0x38))->GetSkeleton();
    fireJoint = skeleton->FindJoint(nameGun);
    propJoint = skeleton->FindJoint(nameProp);
    ((AimModifier *)aimModifier)->Init(AnimSkeleton(skeleton), 2.0f, 0.43633196f,
              skeleton->FindJoint("JO_lumbar1"), skeleton->FindJoint("JO_thoracic"), skeleton->FindJoint("JO_aim"));
    ((AimModifier *)propAimModifier)->Init(AnimSkeleton(skeleton), 2.0f, 0.43633196f,
               skeleton->FindJoint("JO_lumbar1"), skeleton->FindJoint("JO_thoracic"), skeleton->FindJoint(nameProp));
    ((AimModifier *)headTrackModifier)->Init(AnimSkeleton(skeleton), 2.0f, 0.69813114f,
               skeleton->FindJoint("JO_lumbar2"), skeleton->FindJoint("JO_head"), skeleton->FindJoint("JO_eye_L"));
    Choreographer *choreographer = (Choreographer *)anim->choreographer;
    choreographer->AddPoseModifier((Choreographer::PoseModifier *)aimModifier);
    choreographer->AddPoseModifier((Choreographer::PoseModifier *)propAimModifier);
    choreographer->AddPoseModifier((Choreographer::PoseModifier *)headTrackModifier);
    japanese = 1;
    turnAngle = 0.0f;
    turnAnglePending = 0;
    weaponsRemoved = 0;
    if (!SOLDIER_LOWER.Initialized()) {
        SOLDIER_LOWER.Initialize((Skeleton *)anim->skeleton, 1, true);
        SOLDIER_LOWER += "character_root";
        SOLDIER_LOWER += "JO_pelvis";
        SOLDIER_LOWER += "JO_hip_L";
        SOLDIER_LOWER += "JO_hip_R";
        SOLDIER_LOWER += "JO_knee_L";
        SOLDIER_LOWER += "JO_knee_R";
        SOLDIER_LOWER += "JO_ankle_L";
        SOLDIER_LOWER += "JO_ankle_R";
        SOLDIER_LOWER += "JO_ball_L";
        SOLDIER_LOWER += "JO_ball_R";
    }
    if (!SOLDIER_UPPER.Initialized()) {
        SOLDIER_UPPER.Initialize((Skeleton *)anim->skeleton, 1, true);
        SOLDIER_UPPER = ~SOLDIER_LOWER;
        SOLDIER_UPPER += "JO_pelvis";
    }
    if (!SOLDIER_LIPSYNCH.Initialized()) {
        SOLDIER_LIPSYNCH.Initialize((Skeleton *)anim->skeleton, 2, false);
        SOLDIER_LIPSYNCH += "JO_sneer_L";
        SOLDIER_LIPSYNCH += "JO_sneer_R";
        SOLDIER_LIPSYNCH += "JO_cheek_L";
        SOLDIER_LIPSYNCH += "JO_cheek_R";
        SOLDIER_LIPSYNCH += "JO_jaw";
        SOLDIER_LIPSYNCH += "JO_lip_L";
        SOLDIER_LIPSYNCH += "JO_lip_TL";
        SOLDIER_LIPSYNCH += "JO_lip_TM";
        SOLDIER_LIPSYNCH += "JO_lip_TR";
        SOLDIER_LIPSYNCH += "JO_lip_R";
        SOLDIER_LIPSYNCH += "JO_lip_BR";
        SOLDIER_LIPSYNCH += "JO_lip_BM";
        SOLDIER_LIPSYNCH += "JO_lip_BL";
    }
    lipSyncSamples = lipSyncSum = 0.0f;
}
