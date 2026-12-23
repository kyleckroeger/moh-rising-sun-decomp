// AI-assisted reconstruction from GR8E69. See docs/PlayerObject.md.
#include "SoldierInitialize.h"

using namespace SoldierSetup;

static inline void StartExpression(CSoldierObject *soldier) {
    soldier->expression.currentTime = soldier->expression.pendingTime = 0.0f;
    soldier->expression.currentRate = soldier->expression.pendingRate = 0.0f;
    soldier->SetExpression((EExpressionType)4, 1.0f);
}

void CAnimatedPlayer::Init() {
    CAnimObject *anim = (CAnimObject *)this;
    CSoldierObject *soldier = (CSoldierObject *)this;
    anim->Init();
    soldier->expression.current = soldier->expression.pending = soldier->field_f74 = -1;
    soldier->expression.currentBlend = soldier->expression.pendingBlend = 0.0f;
    StartExpression(soldier);
    int choice = rand() % 100;
    if (choice < 50)
        soldier->jaw.SetMotionType((EJawType)5);
    else
        soldier->jaw.SetMotionType((EJawType)6);
    soldier->SetBlink(1);
    choice = rand() % 100;
    if (choice < 25)
        soldier->field_10e8 = 13;
    else if (choice < 50)
        soldier->field_10e8 = 6;
    else if (choice < 75)
        soldier->field_10e8 = 7;
    else
        soldier->field_10e8 = 5;
    soldier->faceAnimationPending = 0;
    ((ISceneNode *)this)->SetCollisionId((EClsnId)29);
    anim->groundCheck = 0;
    soldier->canBePushed = 0;
    currentWeapon = 0;
    memset(soldier->attachSlots, 0, sizeof(soldier->attachSlots));
    memset(weapons, 0, sizeof(weapons));
    CAnimatedVolume *volume = new CAnimatedVolume;
    volume->SetRadius(1.2f);
    SetCenter(*volume, CVector3(0.0f, 0.0f, 0.9f));
    volume->unknown_30 = anim;
    anim->animatedVolume = volume;
    anim->localVolumeType0 = volume;
    anim->worldVolumeType0 = new CAnimatedVolume;
    CVolSphere &lowerSphere = *(CVolSphere *)soldier->localVolumeType1;
    CVolSphere &upperSphere = *(CVolSphere *)soldier->localVolumeType2;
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
        ISceneNode *node = (ISceneNode *)soldier;
        CVector3 right, front, up, origin;
        node->GetRightward(right);
        node->GetForward(front);
        node->GetUpward(up);
        CMatrix &matrix = soldier->defaultEmitterMatrix;
        matrix.SetRight(right);
        matrix.SetFront(front);
        matrix.SetUp(up);
        node->GetPosition(origin);
        right *= soldier->upperTranslation.x;
        front *= soldier->upperTranslation.y;
        up *= soldier->upperTranslation.z;
        origin += right;
        origin += front;
        origin += up;
        matrix.SetPos(origin);
    }
    soldier->emitterActive = 0;
    soldier->voiceHandle = -1;
    soldier->helmetDamageScale = 0.75f;
    soldier->field_1054 = 1;
    soldier->helmetChance = 40;
    CCharacterShadow *shadow = (CCharacterShadow *)soldier->shadowStorage;
    shadow->SetShadowCaster(anim);
    shadow->scale = 1.0f;
    soldier->headTrackPlayer = 0;
    soldier->field_1078 = 0;
    soldier->field_107c = 0;
    soldier->nonVisDestructDisabled = 0;
    soldier->field_338 = 0;
    soldier->mmgFired = 0;
    soldier->hitTimer = 0.0f;
    soldier->mountedGun = 0;
    soldier->otherWeapon = 0;
    soldier->hitCount = 0;
    soldier->headTransState = 0;
    soldier->field_1110.Zero();
    const Skeleton *skeleton = ((WeaponAnimOwner *)((char *)this + 0x38))->GetSkeleton();
    soldier->fireJoint = skeleton->FindJoint("JO_gun");
    soldier->propJoint = skeleton->FindJoint("JO_prop");
    aimModifier.Init(AnimSkeleton(skeleton), 6.0f, 0.43633196f,
                     skeleton->FindJoint("JO_lumbar1"), skeleton->FindJoint("JO_thoracic"), skeleton->FindJoint("JO_aim"));
    ((Choreographer *)anim->choreographer)->AddPoseModifier((Choreographer::PoseModifier *)&aimModifier);
    aimModifier.SetEnabled(true);
    turning = 0;
    soldier->turnAngle = 0.0f;
    if (!SOLDIER_LOWER.Initialized()) {
        SOLDIER_LOWER.Initialize((Skeleton *)anim->skeleton, 1, false);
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
        SOLDIER_UPPER.Initialize((Skeleton *)anim->skeleton, 0, false);
        SOLDIER_UPPER = ~SOLDIER_LOWER;
    }
    player = 0;
    flocoRate = 0.0f;
    flocoCount = 0;
    field_1620.GetSlot(0);
}
