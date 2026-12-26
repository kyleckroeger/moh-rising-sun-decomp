// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic reference; see
// docs/SceneObjects.md. Original source file: Soldier_object.cpp.
#include "profile.h"
#include <map>
#include "DwiContainers.h"
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "ISceneNode.h"
#include "Sphere.h"
#include "VolFrustum.h"
#include "SoldierHands.h"
#include "CRC.h"
#include "SceneObjects.h"
#include "Capsule.h"
#include "SoldierInlines.h"
#include "EAGLTransform.h"
#include "Camera.h"
#include "PlayerObject.h"
#include "AnimatedVolume.h"
#include "BoxSetters.h"
#include "EAGLDraw.h"
#include "AttachableObject.h"
#include "CAISoldierObject.h"
#include <stdlib.h>
#include "WeaponFactory.h"
#include "AIDoodad.h"
#include "Capsule.h"
#include "Volume.h"
#include "StaticObjectFactory.h"
#include "MathFun.h"
#include "SpriteDraw.h"
#include "DrawContext.h"
#include "Viewport.h"
#include "StaticMesh.h"
#include "Light.h"
#include "CharacterShadow.h"
#include "GameSettings.h"
#include "BasisRotation.h"
#include "HitByBulletInfo.h"
#include "AITargeting.h"
#include "ScriptRuntime.h"
#include "Box.h"
#include "SceneNode.h"
#include "CollisionConstraints.h"
#include "AIBehavior.h"
#include "CDBObject.h"
#include "ScriptTimers.h"
#include "Bullet.h"
#include "BSGameObjects.h"
#include "ParticleClock.h"
#include "StringCRC.h"
#include "SoundControls.h"
#include "Thrown.h"
#include "ObjCreate.h"
#include "BSGameObject.h"
#include <string.h>
#include "EnemyTeams.h"
#include "WorldObject.h"
#include "Compartment.h"
#include "../game-containers/TargetTypes.h"

extern "C" int MUTEX_create(void *);
extern "C" void MUTEX_lock(void *);
extern "C" void MUTEX_unlock(void *);
extern int g_bInMultiplayerMode;
extern "C" int MUTEX_destroy(void *);
void *AllocateBoxVolume();
void FreeBoxVolume(void *);
extern CSprite *g_pAlliedIcon, *g_pJapaneseIcon;
extern "C" float sqrtf(float);
extern int g_bTeamDM;
extern int g_bMPEndLevel;
void DebugMsg(const char *, ...);
extern int g_bCoopMultiplayer;
extern float LARGEST_MOVE_PER_TICK;
extern const float COLLISION_TOLERANCE;
void *BSEventGetEventMemoryBlock(unsigned int);
extern int BSObjectTriggerEvent(BSObject *, unsigned short, void *, BSObject *, bool);
extern ISceneNode *g_pDirectHitNode;
extern "C" float acosf(float);
extern "C" float sinf(float);
extern "C" int strcasecmp(const char *, const char *);
extern "C" float atan2f(float, float);
extern "C" float fmodf(float, float);
float MathFunAtan2F(float, float);
float MathFunNormalizeAngleNegativePiToPi(float);
float MathFunGetTiltAngleDiffNoRoll(CVector3 *, CVector3 *, CVector3 *, CVector3 *);
int MathFunTestPercent(long long, long long);
int LUAEvaluateState(void *, const char *, int, const char *);

// The sound library's filter state. The input callback uses the channel byte.
struct LipSyncInput {
    int (*update)(LipSyncInput *, int, void *, void *, int);
};
struct LipSyncFilterState {
    unsigned char unknown_0[8];
    LipSyncInput *input;
    unsigned char unknown_0c[0x1a - 0xc];
    unsigned char channel;
    unsigned int slot; // +0x1c; its place in g_lipSyncSoldier.
};

// Inferred helper: advance one blend channel and stop it at zero or at its limit.
static inline void AdvanceBlend(float *weight, float *rate, const float &limit, int i) {
    weight[i] += rate[i];
    if (weight[i] < 0.0f) {
        weight[i] = 0.0f;
        rate[i] = 0.0f;
    } else if (weight[i] > limit) {
        weight[i] = limit;
        rate[i] = 0.0f;
    }
}

static inline void InitVector(CVector3 &v, float x, float y, float z) {
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = 1.0f;
}

static inline void Difference(CVector3 &delta, const CVector3 &position, const CVector3 &camera) {
    delta.Set(position.x - camera.x, position.y - camera.y, position.z - camera.z);
}

static inline void Cross(CVector3 &right, const CVector3 &front, const CVector3 &up) {
    CVector3 result;
    result.Set(front.y * up.z - front.z * up.y,
               front.z * up.x - front.x * up.z,
               front.x * up.y - front.y * up.x);
    right.Set(result.x, result.y, result.z);
}

static inline void SetScale(CCharacterShadow &shadow, float scale) { shadow.scale = scale; }

static inline void CopyMatrix(CMatrix &out, const CMatrix &from) {
    out = from;
}

static inline void PreMultiply(CMatrix &matrix, const CMatrix &before) {
    CMatrix::s_TempMat = matrix;
    matrix.Multiply(before, CMatrix::s_TempMat);
}

// Inferred: a row as three floats; the original addresses the row before indexing it.
static inline float *RowP(EAGL::Transform &matrix, int i) { return matrix.m[i]; }

static inline void SetCenter(CVolSphere &sphere, const CVector3 &center) { sphere.center = center; }

static inline unsigned char IsAnimationDone(int state) { return state == 1; }

static inline BSObject *ScriptTarget(const CAITarget &target) { return target.scriptObject; }

static inline void SetSub(CVector3 &r, const CVector3 &a, const CVector3 &b) {
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
}

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float sum = a.x * b.x + a.y * b.y;
    sum += a.z * b.z;
    return sum;
}

static inline float LengthOf(const CVector3 &v) {
    float sum = v.x * v.x + v.y * v.y;
    sum += v.z * v.z;
    return sqrtf(sum);
}

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline void SetCross(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    CVector3 r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    out.x = r.x;
    out.y = r.y;
    out.z = r.z;
}

static inline void Transform(CVector3 &out, const CMatrix &m, const CVector3 &p) {
    CVector3 r;
    r.x = p.x * m.row[0].x + p.y * m.row[1].x + p.z * m.row[2].x + m.row[3].x;
    r.y = p.x * m.row[0].y + p.y * m.row[1].y + p.z * m.row[2].y + m.row[3].y;
    r.z = p.x * m.row[0].z + p.y * m.row[1].z + p.z * m.row[2].z + m.row[3].z;
    out = r;
}

static inline void SetHelmetTransform(CThrownObject *helmet, CMatrix &world, const CMatrix &local) {
    CMatrix::s_TempMat = world;
    world.Multiply(local, CMatrix::s_TempMat);
    helmet->SetTMLocalToWorld(world);
}

static inline void TransformPoint(CVector3 &out, const CVector3 &v, const CMatrix &m) {
    out.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x + m.row[3].x;
    out.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y + m.row[3].y;
    out.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z + m.row[3].z;
}

static inline void TransformPoint(CVector3 &v, const CMatrix &m) {
    CVector3 tmp;
    TransformPoint(tmp, v, m);
    v = tmp;
}

static inline float GetZ(const CVector3 &v) { return v.z; }

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline int Reloading(CWeapon *weapon) {
    int active = 0;
    if (weapon)
        active = weapon->reloading;
    return active;
}

static inline void PostMultiply(CMatrix &m, const CMatrix &other) {
    CMatrix::s_TempMat = m;
    m.Multiply(CMatrix::s_TempMat, other);
}

static inline void RotateVector(CVector3 &v, const CMatrix &m) {
    CVector3 temp;
    temp.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x;
    temp.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y;
    temp.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z;
    v = temp;
}

static inline float MoveAngle(CAnimObject *object) {
    float angle = atan2f(-object->moveTarget.x, object->moveTarget.y) - object->yaw;
    // Preserve the original first comparison and repeated wrap for each bound.
    float upper = 3.14159274f;
    float lower = -3.14159274f;
    if (!(angle <= upper)) {
        do {
            angle -= 6.28318548f;
        } while (angle > upper);
    }
    if (!(angle >= lower)) {
        do {
            angle += 6.28318548f;
        } while (angle < lower);
    }
    return angle;
}

static inline bool IsEnemy(const CSoldierObject *one, const CSoldierObject *other) {
    return AreEnemyTeams(one->aiObject->team, other->aiObject->team);
}

static inline void SaveBehavior(CAIObject *ai, EBehaviorType behavior) {
    // The GR8E69 bool serializer operates on the whole four-byte word.
    int enabled = ai->IsBehaviorEnabled(behavior);
    g_GameSettings.SerializeValue((bool &)enabled);
    if (enabled)
        ai->EnableBehavior(behavior);
    else
        ai->DisableBehavior(behavior);
}

void CSoldierObject::AimModifierClient::GetTMLocalToWorld(EAGL::Transform &transform) const {
    soldier->GetTMLocalToWorld(transform);
}

void CSoldierObject::AimClient::GetTarget(COORD3 &out) const {
    CVector3 target;
    const CVector3 &result = target;
    soldier->GetAimTarget(target);
    out.x = target.x;
    out.y = target.y;
    out.z = result.z;
}

void CSoldierObject::LookAtClient::GetTarget(COORD3 &out) const {
    CVector3 target;
    if (soldier->headTrackPlayer)
        g_scene.GetPlayer(0)->GetCamera()->GetPosition(target);
    else
        soldier->GetAimTarget(target);
    const CVector3 &result = target;
    out.x = target.x;
    out.y = target.y;
    out.z = result.z;
}

EALA::Character::Skeleton::Partition CSoldierObject::m_partitionLower;
EALA::Character::Skeleton::Partition CSoldierObject::m_partitionUpper;
EALA::Character::Skeleton::Partition CSoldierObject::m_partitionLipsynch;
static EAGL::DrawTextured eagl_draw_tex;
WeakPtr<CSoldierObject, 8> g_lipSyncSoldier[32];

void CSoldierObject::InitClass() {
    eagl_draw_tex.Init();
    EAGL::GeoPrimState *state = eagl_draw_tex.GetState();
    state->SetPrimitiveType(EAGL::PRIMITIVE_TRIANGLE_STRIP);
    state->SetShading(EAGL::S_GOURAUD);
    state->SetTextureEnable(true);
    state->SetAlphaBlendMode(EAGL::ABM_BLEND);
    state->SetTransparencyMethod(EAGL::TM_ALPHA);
    state->extension.SetZWritesEnable(true);
    state->SetDepthTestMethod((EAGL::DepthTestMethod)1);
    state->SetAlphaCompareValue(0);
    state->SetCullEnable(false);
}

inline CSoldierObject::Mutex::Mutex() { MUTEX_create(storage); }

CSoldierObject::CSoldierObject()
    : constraints(this), aimClient(this), lookAtClient(this),
      aimModifier(&aimClient), propAimModifier(&aimClient), headTrackModifier(&lookAtClient),
      lipSyncSum(0.0f), lipSyncSamples(0.0f), flagTeam(-1), aiObject(0) {
    lipsyncBlendWeight = 0.0f;
    lipSyncSamples = 0.0f;
    lipSyncSum = 0.0f;
    lipsynchEnabled = 0;
    lipSyncFilterDef.field_4 = 32;
    lipSyncFilterDef.field_8 = 31;
    lipSyncFilterDef.init = LipSyncFilterInit;
    lipSyncFilterDef.update = LipSyncFilterUpdate;
    lipSyncFilterDef.restore = LipSyncFilterRestore;
    lipSyncFilterDef.owner = this;
}

void CSoldierObject::Init() {
    CAnimObject::Init();
    groundCheck = 1;
    field_f74 = -1;
    expression.current = expression.pending = -1;
    expression.currentBlend = expression.pendingBlend = 0.0f;
    expression.currentTime = expression.pendingTime = 0.0f;
    expression.currentRate = expression.pendingRate = 0.0f;
    SetMood((EMoodType)0);
    int choice;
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
    SetCollisionId((EClsnId)2);
    canBePushed = 1;
    currentWeaponSlot = 0;
    memset(attachSlots, 0, sizeof(attachSlots));
    memset(weapons, 0, sizeof(CWeapon *) * 4);
    if (g_bInMultiplayerMode) {
        static float STAND_HEIGHT = 0.5f;
        CVolCapsule *capsule = new CVolCapsule;
        localVolumeType0 = capsule;
        capsule->SetRadius(0.4f);
        capsule->line = CLine3(CVector3(0.0f, 0.0f, -0.5f), CVector3(0.0f, 0.0f, STAND_HEIGHT));
        worldVolumeType0 = new CVolCapsule;
    } else {
        CAnimatedVolume *volume = new CAnimatedVolume;
        volume->SetRadius(1.2f);
        SetCenter(*volume, CVector3(0.0f, 0.0f, 0.9f));
        volume->unknown_30 = this;
        animatedVolume = volume;
        localVolumeType0 = volume;
        worldVolumeType0 = new CAnimatedVolume;
    }
    CVolSphere &lowerSphere = localVolumeType1;
    CVolSphere &upperSphere = localVolumeType2;
    lowerSphere.radius = 0.3f;
    SetCenter(lowerSphere, CVector3(0.0f, 0.0f, 0.3f));
    upperSphere.radius = 1.0f;
    SetCenter(upperSphere, CVector3(0.0f, 0.0f, 0.9f));
    CVolBox *box = (CVolBox *)AllocateBoxVolume();
    box->SetBasis(CVector3(1.0f, 0.0f, 0.0f), CVector3(0.0f, 1.0f, 0.0f), CVector3(0.0f, 0.0f, 1.0f));
    box->SetWidth(0.75f);
    box->halfDepth = 0.3f;
    box->SetHeight(1.6f);
    box->SetCenter(CVector3(0.0f, 0.0f, box->halfHeight));
    localVolumeType3 = box;
    worldVolumeType3 = (CVolBox *)AllocateBoxVolume();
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
    CCharacterShadow *cast = &shadow;
    cast->SetShadowCaster(this);
    cast->scale = 1.0f;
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
    const EALA::Character::Skeleton *skeleton = GetSkeleton();
    fireJoint = skeleton->FindJoint("JO_gun");
    propJoint = skeleton->FindJoint("JO_prop");
    aimModifier.Init(skeleton->GetAnimSkeleton(), 2.0f, 0.43633196f,
              skeleton->FindJoint("JO_lumbar1"), skeleton->FindJoint("JO_thoracic"), skeleton->FindJoint("JO_aim"));
    propAimModifier.Init(skeleton->GetAnimSkeleton(), 2.0f, 0.43633196f,
               skeleton->FindJoint("JO_lumbar1"), skeleton->FindJoint("JO_thoracic"), skeleton->FindJoint("JO_prop"));
    headTrackModifier.Init(skeleton->GetAnimSkeleton(), 2.0f, 0.69813114f,
               skeleton->FindJoint("JO_lumbar2"), skeleton->FindJoint("JO_head"), skeleton->FindJoint("JO_eye_L"));
    choreographer.AddPoseModifier(&aimModifier);
    choreographer.AddPoseModifier(&propAimModifier);
    choreographer.AddPoseModifier(&headTrackModifier);
    japanese = 1;
    turnAngle = 0.0f;
    turnAnglePending = 0;
    weaponsRemoved = 0;
    if (!m_partitionLower.Initialized()) {
        m_partitionLower.Initialize(&this->skeleton, 1, true);
        m_partitionLower += "character_root";
        m_partitionLower += "JO_pelvis";
        m_partitionLower += "JO_hip_L";
        m_partitionLower += "JO_hip_R";
        m_partitionLower += "JO_knee_L";
        m_partitionLower += "JO_knee_R";
        m_partitionLower += "JO_ankle_L";
        m_partitionLower += "JO_ankle_R";
        m_partitionLower += "JO_ball_L";
        m_partitionLower += "JO_ball_R";
    }
    if (!m_partitionUpper.Initialized()) {
        m_partitionUpper.Initialize(&this->skeleton, 1, true);
        m_partitionUpper = ~m_partitionLower;
        m_partitionUpper += "JO_pelvis";
    }
    if (!m_partitionLipsynch.Initialized()) {
        m_partitionLipsynch.Initialize(&this->skeleton, 2, false);
        m_partitionLipsynch += "JO_sneer_L";
        m_partitionLipsynch += "JO_sneer_R";
        m_partitionLipsynch += "JO_cheek_L";
        m_partitionLipsynch += "JO_cheek_R";
        m_partitionLipsynch += "JO_jaw";
        m_partitionLipsynch += "JO_lip_L";
        m_partitionLipsynch += "JO_lip_TL";
        m_partitionLipsynch += "JO_lip_TM";
        m_partitionLipsynch += "JO_lip_TR";
        m_partitionLipsynch += "JO_lip_R";
        m_partitionLipsynch += "JO_lip_BR";
        m_partitionLipsynch += "JO_lip_BM";
        m_partitionLipsynch += "JO_lip_BL";
    }
    lipSyncSamples = lipSyncSum = 0.0f;
}

void CSoldierObject::InitAI() {
    aiDoodad.Init(this);
    InitAI2();
}

void CSoldierObject::InitAI2() {
    CAISoldierDoodad *doodad = &aiDoodad;
    aiObject = (CAISoldierObject *)doodad->CAISoldierDoodad::GetAIObject();
    aiObject->SetSoldierObject(this);
    for (int i = 0; i < 4; i++) {
        if (weapons[i])
            weapons[i]->RegisterWithAI();
    }
}

CAIObject *CSoldierObject::GetAIObject() { return (CAIObject *)aiObject; }

CSoldierObject::~CSoldierObject() {
    MUTEX_destroy(lipsyncMutex.storage);
    if (localVolumeType0) delete localVolumeType0;
    if (worldVolumeType0) delete worldVolumeType0;
}

void CSoldierObject::CleanUp() {
    if (localVolumeType0) {
        delete localVolumeType0;
        localVolumeType0 = 0;
    }
    if (worldVolumeType0) {
        delete worldVolumeType0;
        worldVolumeType0 = 0;
    }
    if (localVolumeType3) {
        FreeBoxVolume(localVolumeType3);
        localVolumeType3 = 0;
    }
    if (worldVolumeType3) {
        FreeBoxVolume(worldVolumeType3);
        worldVolumeType3 = 0;
    }
    RemoveWeapons();
    int slot = GetAttachPoint("head");
    if (slot != -1) {
        if (attachSlots[slot].active && !attachSlots[slot].keepObject)
            CStaticObjectFactory::DeallocateStaticObject(attachSlots[slot].object);
    }
    aiDoodad.CleanUp();
    shadow.Release();
}

void CSoldierObject::RemoveWeapons() {
    DetachObject("lt_hand");
    DetachObject("rt_hand");
    DetachObject("JO_prop");
    DetachObject("JO_gun");
    for (int i = 0; i < 4; i++) {
        if (weapons[i]) {
            if (g_scene.IsNodeInScene(weapons[i]))
                g_scene.Remove(*weapons[i]);
            g_WeaponFactory.DestroyWeapon(weapons[i]);
            weapons[i] = 0;
        }
    }
    if (otherWeapon) {
        g_WeaponFactory.DestroyWeapon(otherWeapon);
        otherWeapon = 0;
    }
}

int CSoldierObject::SetFaceAnimationState(unsigned short state, int) {
    faceAnimationState = state;
    faceAnimationPending = 1;
    return 0;
}

void CSoldierObject::UpdateAnimation(float dt) {
    CAnimObject::UpdateAnimation(dt);
    if (faceAnimationPending)
        faceAnimationPending = 0;
    if (expression.current >= 0) {
        int none = -1;
        if (expression.currentBlend == 0.0f && expression.pending >= 0) {
            expression.current = expression.pending;
            expression.currentBlend = expression.pendingBlend;
            expression.currentRate = 0.0f;
            expression.currentTime = expression.pendingTime;
            expression.pending = none;
        }
        for (int i = 0; i < 2; ++i)
            AdvanceBlend(&expression.currentBlend, &expression.currentRate, (&expression.currentTime)[i], i);
    }
    blinkTimer -= dt * 0.016683351f;
    if (blinkTimer <= 0.0f) {
        blinkPhaseEnd[0] = blinkOpenTime;
        blinkPhaseEnd[1] = blinkOpenTime + blinkCloseTime;
        blinkPhaseEnd[2] = blinkPhaseEnd[1] + blinkHoldTime;
        float extra;
        if (stateDone != 1)
            extra = 0.0f;
        else
            extra = blinkMaxInterval;
        blinkTimer = MathFunRandomReal(blinkMinInterval, blinkMaxInterval) + blinkPhaseEnd[2] + extra;
    }
    // The eyelid weight Frontline applies to the head is still computed here, but nothing reads it.
    float blink = 0.0f;
    if (blinkTimer >= blinkPhaseEnd[0] && blinkTimer <= blinkPhaseEnd[1])
        blink = 1.0f;
    else if (blinkTimer > blinkPhaseEnd[1] && blinkTimer < blinkPhaseEnd[2])
        blink = 1.0f - (blinkTimer - blinkPhaseEnd[1]) / (blinkPhaseEnd[2] - blinkPhaseEnd[1]);
    else if (blinkTimer < blinkPhaseEnd[0])
        blink = blinkTimer / blinkPhaseEnd[0];
    jaw.Update(dt);
}

void CSoldierObject::DrawTeamFlag(CDrawContext &context, void **parameters) {
    static const COORD4 pos[] = {
        {-0.3f, 0.0f, 0.3f, 1.0f}, {0.3f, 0.0f, 0.3f, 1.0f},
        {0.3f, 0.0f, 0.0f, 1.0f}, {-0.3f, 0.0f, 0.0f, 1.0f}
    };
    static const COORD4 tex[] = {
        {0.0f, 0.0f, 1.0f, 1.0f}, {0.97f, 0.0f, 1.0f, 1.0f},
        {0.97f, 0.97f, 1.0f, 1.0f}, {0.0f, 0.97f, 1.0f, 1.0f}
    };
    const float opaque = 255.0f, clear = 0.0f;
    const float farLimit = 8.0f, nearLimit = 1.5f;
    const float projectionScale = 1.428148f;
    // The original aligns these two to 16 bytes, unlike the other vectors.
    static CVector3 drawOffset __attribute__((aligned(16))) = CVector3(0.0f, 0.0f, 1.8f);
    if (!g_bInMultiplayerMode || g_bMPEndLevel)
        return;
    CSoldierObject *soldier = (CSoldierObject *)parameters[0];
    CSprite *icon = 0;
    if (soldier->flagTeam > -1)
        icon = soldier->flagTeam == 0 ? g_pAlliedIcon : g_pJapaneseIcon;
    if (!icon)
        return;
    CMatrix matrix;
    matrix.Ident();
    CVector3 position = ((CMatrix *)parameters[1])->GetPos();
    CVector3 delta;
    Difference(delta, position, context.camera->localToWorld.GetPos());
    float distance = sqrtf(delta.LengthSquared());
    float scale = context.camera->projectionX * projectionScale;
    distance *= scale;
    float alpha;
    if (!(distance <= farLimit))
        alpha = opaque;
    else if (!(distance >= nearLimit))
        alpha = clear;
    else
        alpha = distance * 39.23077f + (-58.84616f);
    if (alpha <= 0.0f)
        return;
    EAGL::Colour storage;
    EAGL::Colour &colour = storage;
    colour.packed = 0xffffff00 | (int)alpha;
    matrix.SetPos(position);
    CVector3 front = context.camera->localToWorld.GetFront();
    static CVector3 up __attribute__((aligned(16))) = CVector3(0.0f, 0.0f, 1.0f);
    CVector3 right;
    front.x = -front.x;
    front.y = -front.y;
    front.z = -front.z;
    Cross(right, front, up);
    float length = sqrtf(right.LengthSquared());
    if (length != 0.0f)
        right *= 1.0f / length;
    matrix.SetFront(front);
    matrix.SetRight(right);
    matrix.SetUp(up);
    matrix.PreTranslate(drawOffset);
    eagl_draw_tex.SetTexture(icon->texture);
    EAGL::DrawTextured &draw = eagl_draw_tex;
    draw.SetModelMatrix((const MATRIX4 &)matrix);
    draw.Begin(EAGL::PRIMITIVE_TRIANGLE_STRIP);
    const COORD4 *positions = pos;
    const COORD4 *texcoords = tex;
    draw.AddVertex((const COORD3 &)positions[0], colour, (const COORD2 &)texcoords[0]);
    draw.AddVertex((const COORD3 &)positions[1], colour, (const COORD2 &)texcoords[1]);
    draw.AddVertex((const COORD3 &)positions[3], colour, (const COORD2 &)texcoords[3]);
    draw.AddVertex((const COORD3 &)positions[2], colour, (const COORD2 &)texcoords[2]);
    draw.End();
    draw.InternalFlush();
}

int CSoldierObject::ShouldDrawFlag(CDrawContext &context) {
    if (flagTeam > -1 && g_bInMultiplayerMode && g_bTeamDM && !g_bMPEndLevel) {
        int count = g_scene.playerCount;
        for (int i = 0; i < count; i++) {
            CPlayerObject *player = g_scene.GetPlayer(i);
            if (player->viewWord == context.viewport->view)
                return player->GetTeam() == flagTeam;
        }
    }
    return 0;
}

void CSoldierObject::Draw(CDrawContext &context) {
    if (!g_cheats.unknown_2c && ShouldDrawFlag(context)) {
        DrawCommand command;
        command.sortKey = (int)mesh->model;
        command.secondKey = (unsigned int)this;
        command.execute = DrawTeamFlag;
        command.parameters[0] = this;
        command.parameters[1] = &transform;
        context.AddCommand((ERenderBins)9, command);
    }
    if (!poseEvaluated) {
        DebugMsg("CSoldierObject::Draw(): animation for 0x%08x has not been updated.\n                        Skipping draw that would result in a frame of still pose.\n\n", this);
        return;
    }
    CMatrix *saved = context.modelView;
    context.modelView = &transform;
    if (fade.AreFading())
        SetScale(shadow, fade.GetShadowAlphaScale());
    if (!g_cheats.unknown_2c) {
        CAnimObject::Draw(context);
        int present = 1;
        if (!headMesh)
            present = 0;
        if (present) {
            void (*execute)(CDrawContext &, void **) = DrawMesh;
            DrawCommand command;
            EAGL::Model *model = headMesh->model;
            command.sortKey = (int)model;
            command.secondKey = (unsigned int)this;
            command.execute = execute;
            command.parameters[0] = this;
            command.parameters[1] = headMesh;
            command.parameters[2] = (void *)1;
            context.AddCommand((ERenderBins)5, command);
            int flag = headMesh->noSortedPass;
            if (!flag) {
                const MATRIX4 *viewMatrix = (const MATRIX4 *)&context.modelView;
                COORD3 center;
                center.x = model->boundCenter.x;
                center.y = model->boundCenter.y;
                center.z = model->boundCenter.z;
                float radius = model->boundRadius;
                CMatrix m = JointMatrices()[1];
                PostMultiply(m, transform);
                CVector3 origin(0.0f, 0.0f, 0.0f);
                CVector3 t;
                ::Transform(t, m, origin);
                center.x = t.x;
                center.y = t.y;
                center.z = t.z;
                float depth;
                ClipSphere(*viewMatrix, center, context.camera->nearClip, radius, depth);
                context.modelView = &transform;
                depth *= depth;
                const float limit = 1000000.0f;
                if (!(depth <= limit))
                    depth = limit;
                depth *= 256.0f;
                DrawCommand command2;
                command2.sortKey = (int)depth;
                command2.secondKey = (unsigned int)model;
                command2.execute = execute;
                command2.unknown_08 = (unsigned int)this;
                command2.parameters[0] = this;
                command2.parameters[1] = headMesh;
                command2.parameters[2] = (void *)flag;
                context.AddCommand((ERenderBins)9, command2);
            }
        }
    }
    context.modelView = saved;
    CMatrix attachment;
    for (unsigned int i = 0; i < 8; ++i) {
        context.drawArgument = (int)this;
        if (!attachSlots[i].active)
            continue;
        attachment = transform;
        PreMultiply(attachment, *attachSlots[i].matrix);
        if (attachSlots[i].hasInverse)
            PreMultiply(attachment, attachSlots[i].inverse);
        context.modelView = &attachment;
        if (attachSlots[i].keepObject) {
            ((CStaticMesh *)attachSlots[i].object)->Draw(context, 0, 3, (ERenderBins)4, (ERenderBins)9);
        } else {
            attachSlots[i].object->SetTMLocalToWorld(attachment);
            CStaticMesh *mesh = attachSlots[i].object->model;
            if (attachSlots[i].object->IsDrawEnabled())
                mesh->Draw(context, 0, 3, (ERenderBins)4, (ERenderBins)9);
            if (weapons[currentWeaponSlot] && mesh == weapons[currentWeaponSlot]->model) {
                context.drawArgument = 0;
                DrawMuzzleFlash(context, weapons[currentWeaponSlot], false);
            }
        }
    }
    context.drawArgument = 0;
    if (mmgFired && otherWeapon)
        DrawMuzzleFlash(context, otherWeapon, true);
    context.modelView = saved;
    mmgFired = 0;
    mountedGun = 0;
    shadow.CCharacterShadow::Draw(context);
}

void CSoldierObject::DrawMuzzleFlash(CDrawContext &context, CWeapon *weapon, bool mounted) {
    IMovingSceneNode *flash = (IMovingSceneNode *)weapon->muzzleFlash;
    if (!flash || (!weapon->GetMuzzleFlashStatus() && !mounted) || (((int)weapon->field_354 & 3) && !mounted))
        return;
    CMatrix storage;
    CMatrix &world = storage;
    if (!mounted) {
        world = transform;
        PreMultiply(world, *attachSlots[emitterSlot].matrix);
        CMatrix emitter = emitterMatrix;
        RotateRoll(emitter, weapon->field_35c);
        PreMultiply(world, emitter);
        if (!g_bInMultiplayerMode && !g_bCoopMultiplayer) {
            CMatrix scale;
            scale.BuildScale(weapon->field_364);
            PreMultiply(world, scale);
        }
    } else {
        CAttachableObject::AttachMesh *mesh = *(CAttachableObject::AttachMesh **)mountedGun->model;
        int count = mesh->nodeCount;
        CAttachableObject::AttachMesh::Node *node = mesh->nodes;
        world = mountedGun->transform;
        for (int i = 0; i < count; ++i, ++node) {
            if (node->id == 0xe6e804d5) {
                PreMultiply(storage, node->matrix);
                break;
            }
        }
        RotateRoll(storage, weapon->field_35c);
    }
    flash->SetTMLocalToWorld(storage);
    flash->Draw(context);
}

int g_bHulkArms = 0;

void CSoldierObject::BeginUpdate(float dt) {
    float elapsed = dt * (1.0f / 60.0f);
    if (aiObject && aiObject->locomotion.teleportPending) {
        SetAttached(false);
        SetPosition(aiObject->locomotion.teleportPosition);
        aiObject->locomotion.teleportPending = 0;
    }
    CAnimObject::BeginUpdate(dt);
    shadow.Update(dt);
    aiObject->PreUpdate();
    if (weapons[currentWeaponSlot]) {
        weapons[currentWeaponSlot]->Update(dt, false);
        otherWeapon->Update(dt, false);
    }
    fade.Update(elapsed);
    if (fade.AreFading())
        velocity.Zero();
    if (!(hitTimer <= 0.0f))
        hitTimer -= elapsed;
    else if (!(hitTimer >= 0.0f)) {
        hitTimer = 0.0f;
        hitCount = 0;
    }
    if (!IsAnimationDone(stateDone) || (lipsynchEnabled && lipsyncBlendWeight == 0.0f)) {
        lipsynchEnabled = 0;
        choreographer.Disable(&m_partitionLipsynch);
    } else if (!lipsynchEnabled && lipsyncBlendWeight != 0.0f) {
        lipsynchEnabled = 1;
        choreographer.SetState("lipsynch:normal", 0, 0.25f, &m_partitionLipsynch);
        choreographer.Enable(&m_partitionLipsynch);
    }
    if (headTrackPlayer) {
        CVector3 target, position, right, forward;
        GetPosition(position);
        GetRightward(right);
        GetForward(forward);
        g_scene.GetPlayer(0)->GetCamera()->GetPosition(target);
        float pan = MathFunGetPanAngleDiffNoRoll(&position, &target, &right);
        headTrackModifier.active = (pan > 0.69813114f || !(pan >= -0.69813114f)) ? 1 : 0;
    }
    if (g_bHulkArms || g_cheats.hugeArms) {
        static int rArmJoint = -1, lArmJoint = -1;
        static int modJoints[32];
        static int numJoints = -1;
        if (numJoints < 0) {
            EALA::Character::Skeleton *skeleton = GetSkeleton();
            rArmJoint = skeleton->FindJoint("JO_shoulder_R");
            lArmJoint = skeleton->FindJoint("JO_shoulder_L");
            EAGLAnim::Skeleton *bones = skeleton->GetAnimSkeleton();
            EAGLAnim::BoneData *joints = bones->GetBoneData();
            int count = bones->GetNumBones();
            for (int i = 0; i < count; ++i) {
                int parent = i;
                while (parent >= 0 && parent != rArmJoint && parent != lArmJoint)
                    parent = joints[parent].mParentIdx;
                if (parent >= 0)
                    modJoints[++numJoints] = i;
            }
        }
        EALA::Character::Skeleton &current = this->skeleton;
        EAGL::Transform *matrices = current.matrices;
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

void CSoldierObject::UpdateAI(float dt) {
    {
        CVector3 right, front, up, origin;
        right = defaultEmitterMatrix.GetRight();
        front = defaultEmitterMatrix.GetFront();
        up = defaultEmitterMatrix.GetUp();
        GetPosition(origin);
        right *= upperTranslation.x;
        front *= upperTranslation.y;
        up *= upperTranslation.z;
        origin += right;
        origin += front;
        origin += up;
        defaultEmitterMatrix.SetPos(origin);
    }

    CAIObject *ai = (CAIObject *)aiObject;
    BSObject *script = ScriptTarget(ai->targeting.GetTarget());
    CAIObject *target = (CAIObject *)ai->targeting.GetTarget().aiObject;
    if (script && script->gameObject)
        weakNode.Assign(script->gameObject->GetSceneNode());
    else if (target)
        weakNode.Assign(target->GetSceneNode());
    else
        weakNode.Assign(0);
    aiObject->Update(dt);
}

void CSoldierObject::AttemptUpdate(float dt) {
    collidedThisFrame = 0;
    CAnimObject::AttemptUpdate(dt);
    constraints.first.clear();
    constraints.second.clear();
    constraints.actors.clear();
    moveBlend = 0.0f;
    UpdateCollisionVolumes();
}

void CSoldierObject::CommitUpdate() {
    CAnimObject::CommitUpdate();
    previousPosition = transform.GetPos();
    if (fade.AreFading() && !weaponsRemoved && fade.HalfDone()) {
        weaponsRemoved = 1;
        RemoveWeapons();
    }
}

void CSoldierObject::UpdateLocalBoundingVolume(ISceneNode::EVolumeType type, const CVector3 &min, const CVector3 &max) {
    if (type == 3)
        ((CVolBox *)localVolumeType3)->SetCorners(min, max);
}

IVolume *CSoldierObject::GetLocalBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return localVolumeType3;
    case 0:
        return localVolumeType0;
    case 1:
        return (IVolume *)&localVolumeType1;
    case 2:
        return (IVolume *)&localVolumeType2;
    case 4:
        return 0;
    }
    return 0;
}

IVolume *CSoldierObject::GetWorldBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return worldVolumeType3;
    case 0:
        return worldVolumeType0;
    case 1:
        return (IVolume *)&worldVolumeType1;
    case 2:
        return (IVolume *)&worldVolumeType2;
    case 4:
        return 0;
    }
    return 0;
}

// Stand-in for a function the linker removed. Proven: a 1 and a 0 in the pool between the constants of CommitUpdate and
// BumpType, which no surviving code reads. Guessed: everything else.
float RemovedFunction(bool set) { return set ? 1.0f : 0.0f; }

static int BumpType(EClsnId lhs, EClsnId rhs) {
    int groups[][2] = {
        {2, 0}, {13, 0}, {1, 1}, {5, 1}, {7, 2}, {25, 2}, {-1, 2}
    };
    int left = -1;
    int right = -1;
    for (unsigned i = 0; i < sizeof(groups) / sizeof(groups[0]); ++i) {
        if (lhs == groups[i][0]) left = groups[i][1];
        if (rhs == groups[i][0]) right = groups[i][1];
    }
    int events[][3] = {
        {0, 0, 190}, {0, 1, 189}, {0, 2, 191},
        {1, 0, 189}, {1, 1, 190}, {1, 2, 191},
        {2, 0, 191}, {2, 1, 191}, {2, 2, 191}
    };
    int result = -1;
    for (unsigned i = 0; i < sizeof(events) / sizeof(events[0]); ++i) {
        if (left == events[i][0] && right == events[i][1]) {
            result = events[i][2];
            break;
        }
    }
    return result;
}

void CSoldierObject::UpdateCollisionVolumes() {
    const CMatrix &transform = this->transform;
    worldVolumeType1.TransformedCopy(localVolumeType1, transform);
    worldVolumeType2.TransformedCopy(localVolumeType2, transform);
}

int CSoldierObject::Constrain(float) {
    if (collidedThisFrame || attached)
        return 1;
    CVector3 start = transform.GetPos();
    int satisfied = constraints.SatisfyConstraints(transform, 1.0f, 1.0f, 1.0f);
    CVector3 moved;
    CVector3 end = transform.GetPos();
    SetSub(moved, end, start);
    moved *= 1.0f / animStep;
    float speed = sqrtf(moved.x * moved.x + moved.y * moved.y + moved.z * moved.z);
    if (!(speed <= LARGEST_MOVE_PER_TICK)) {
        float s = LARGEST_MOVE_PER_TICK / speed;
        moved *= s;
        moved *= animStep;
        start += moved;
        transform.SetPos(start);
    }
    return satisfied;
}

struct SurfaceRef {
    unsigned char unknown_0[12];
    short material;
    unsigned short surface;
};

void CSoldierObject::OnCollision(const CCollision &collision) {
    CAnimObject::OnCollision(collision);
    int bumped = 0;
    bool first = collision.first == this;
    ISceneNode *other = (ISceneNode *)(collision.first != this ? collision.first : collision.second);
    if (canBePushed || (!other->AsPlayerObject() && !other->AsSoldierObject()))
        constraints.AddConstraints(collision, first);
    int climbing = 0;
    for (SClsnContact *contact = collision.contacts; contact; contact = contact->next) {
        if (contact->separation > COLLISION_TOLERANCE)
            continue;
        const float walkable = 0.642f;
        const SurfaceRef *surface = (const SurfaceRef *)contact->feature;
        if (!hurtling || !(velocity.z >= 0.0f)) {
            if (contact->normal.z > walkable ||
                (surface && CSurfaceType::IsClimbable(surface->surface, surface->material >= 0) && !(contact->normal.z <= 0.01f)))
                climbing = 1;
        }
        if (!climbing && !(contact->normal.z > walkable))
            bumped = 1;
        if (other->AsWorldObject() && !(contact->normal.z <= moveBlend)) {
            moveBlend = contact->normal.z;
            const SurfaceRef *s = (const SurfaceRef *)contact->feature;
            if (s)
                groundSound = CSurfaceType::GetSoundIndex(s->surface, s->material >= 0);
            else
                groundSound = 40;
        }
    }
    onGround = climbing;
    if (other->AsSoldierObject() || other->AsPlayerObject()) {
        EClsnId id = GetCollisionId();
        EClsnId otherId = other->GetCollisionId();
        if (id > 30)
            id = (EClsnId)2;
        if (otherId > 30)
            otherId = (EClsnId)2;
        int event = BumpType(id, otherId);
        if (!other->AsPlayerObject())
            BSObjectTriggerEvent(script, (unsigned short)event, other->GetScriptObject(), 0, true);
        CPlayerObject *player = other->AsPlayerObject();
        if (player) {
            if (player->GetAIObject()->status.GetVarValue((aistatus_var)4) == 1)
                BSObjectTriggerEvent(script, (unsigned short)event, other->GetScriptObject(), 0, true);
            if (aiObject)
                ((CBuddyFollowBehavior *)aiObject->FindMatchingBehavior((EBehaviorType)2))->BumpPlayer();
        }
    } else if (other->AsWorldObject()) {
        if (bumped) {
            hurtling = 0;
            BSObjectTriggerEvent(script, 171, (void *)&collision, 0, true);
        } else if (onGround && hurtling) {
            hurtling = 0;
            BSObjectTriggerEvent(script, 141, (void *)&collision, 0, true);
        }
    } else if (other->AsStaticObject() || other->AsHierObject()) {
        CVector3 up(0.0f, 0.0f, 1.0f);
        bool on = false;
        // As in the original, this walks the contact records as if contiguous; it does not follow next.
        const SClsnContact *contact = collision.contacts;
        while (contact) {
            if (!(Dot(contact->normal, up) <= 0.8f)) {
                on = true;
                break;
            }
            contact++;
        }
        if (on) {
            hurtling = 0;
            BSObjectTriggerEvent(script, 141, (void *)&collision, 0, true);
        } else {
            hurtling = 0;
            BSObjectTriggerEvent(script, 192, (void *)&collision, 0, true);
        }
    }
}

void CSoldierObject::SetAttachedLight(CLight *light, const CVector3 &offset) {
    if (light) {
        CMatrix matrix;
        CMatrix *saved = &matrix;
        GetTMLocalToWorld(*saved);
        saved->PreTranslate(offset);
        light->SetTMLocalToWorld(*saved);
    }
}

int CSoldierObject::AddWeapon(int slot, int crc, int ammo) {
    if (weapons[slot])
        g_WeaponFactory.DestroyWeapon(weapons[slot]);
    if (crc == (int)0xfb9630c9) {
        weapons[slot] = 0;
        return 1;
    }
    weapons[slot] = g_WeaponFactory.CreateWeaponByCRC(crc, (ISceneNode *)this, ammo);
    if (weapons[slot])
        return 1;
    return 0;
}

void CSoldierObject::GetLookMatrix(CMatrix &out) {
    int attach = GetAttachPoint("VisionCone");
    out = transform;
    if (attach != -1) {
        const CMatrix *point = (const CMatrix *)skeleton.FindAttachPoint("VisionCone");
        if (point) {
            CMatrix::s_TempMat = out;
            out.Multiply(*point, CMatrix::s_TempMat);
        }
    }
}

long long MathFunRandomI64(long long, long long);

void CSoldierObject::HandleBulletCollision(CBullet *bullet, const CCollision &collision) {
    if (bullet->AsProjectile() && bullet->AsProjectile()->GetScriptBulletType() == 28)
        return;
    CProjectileBullet *projectile = bullet->AsProjectile();
    CThrownBullet *thrown = bullet->AsThrown();
    if (projectile) {
        BS_STRUCT_HitByBulletInfo_struct *info = (BS_STRUCT_HitByBulletInfo_struct *)BSEventGetEventMemoryBlock(32);
        info->bulletType = bullet->GetScriptBulletType();
        info->damage = bullet->GetDamage();
        if (info->bulletType == 1 && hitTimer == 0.0f)
            hitTimer = 0.25f;
        if (hitTimer > 0.0f)
            info->hitCount = ++hitCount;
        else
            info->hitCount = 1;
        ISceneNode *firer = bullet->GetFiredBy();
        if (firer)
            info->source = firer->GetScriptObject();
        else
            info->source = 0;
        CVector3 direction, forward, right;
        bullet->GetForward(direction);
        GetForward(forward);
        GetRightward(right);
        float front = Dot(forward, direction);
        float side = Dot(right, direction);
        if (side < -0.7071f)
            info->direction = 3;
        else if (side > 0.7071f)
            info->direction = 2;
        else if (front < 0.0f)
            info->direction = 0;
        else
            info->direction = 1;
        const SClsnContact *contact = collision.contacts;
        int stopped = 0;
        info->location = contact->feature;
        switch (info->location) {
        case 3: case 4: case 5: case 6: case 7: case 8:
        case 13: case 14: case 15: case 16: case 17: case 18: case 19: case 20:
            if (!g_bInMultiplayerMode)
                info->damage *= 0.5f;
            break;
        case 0: case 1: {
            float scale = 1.0f;
            if (!g_bInMultiplayerMode) {
                if (MathFunRandomI64(0, 100) < helmetChance) {
                    stopped = EjectHelmet(bullet, collision);
                    if (stopped)
                        scale = helmetDamageScale;
                }
            }
            info->damage = info->damage * 3.0f * scale;
            break;
        }
        case 2: case 9: case 10: case 11: case 12:
            break;
        }
        if (g_cheats.oneShotKillsEnemies)
            info->damage = 1000.0f;
        if (g_cheats.headShotsOnly && (unsigned)info->location > 1)
            info->damage = 0.0f;
        if (g_bInMultiplayerMode && g_GameSettings.profile->field_32074 >= 0 && g_bTeamDM &&
            firer->AsMovingNode()->GetTeam() == GetTeam())
            info->damage = 0.0f;
        BSObjectTriggerEvent(script, 40, info, 0, false);
        if (firer && firer->AsPlayerObject() && !(firer->AsPlayerObject()->pathFlags & 0x8000) &&
            GetAIObject() && GetAIObject()->team == 2 &&
            info->hitCount <= 1) {
            g_GameSettings.Set_hits(1, false);
            switch (info->location) {
            case 3: case 4: case 5:
                g_GameSettings.Set_shotLocation(1, (EShotLocations)1, false);
                break;
            case 6: case 7: case 8:
                g_GameSettings.Set_shotLocation(1, (EShotLocations)2, false);
                break;
            case 13: case 14: case 15:
                g_GameSettings.Set_shotLocation(1, (EShotLocations)4, false);
                break;
            case 16: case 17: case 18:
                g_GameSettings.Set_shotLocation(1, (EShotLocations)5, false);
                break;
            case 19: case 20:
                g_GameSettings.Set_shotLocation(1, (EShotLocations)6, false);
                break;
            case 0: case 1:
                g_GameSettings.Set_shotLocation(1, (EShotLocations)0, false);
                break;
            case 2: case 9: case 10: case 11: case 12:
                g_GameSettings.Set_shotLocation(1, (EShotLocations)3, false);
                break;
            }
        }
        PlayImpactSound(stopped ? 1 : 41, 1, contact->position, false);
        IMovingSceneNode *blood = (IMovingSceneNode *)CPSManager::Create(GetStringCRC("enemyhit"), 1, (eParticleSystem)0);
        if (blood) {
            CMatrix matrix;
            matrix.Ident();
            CVector3 up, across;
            CVector3 xAxis(1.0f, 0.0f, 0.0f);
            if (__builtin_fabsf(Dot(contact->normal, xAxis)) <= 0.9999f) {
                SetCross(across, contact->normal, xAxis);
                Normalize(across);
                SetCross(up, across, contact->normal);
                Normalize(up);
            } else {
                CVector3 zAxis(0.0f, 0.0f, 1.0f);
                SetCross(up, contact->normal, zAxis);
                Normalize(up);
                SetCross(across, contact->normal, up);
                Normalize(across);
            }
            CMatrix *m = &matrix;
            m->SetRight(up);
            m->SetFront(across);
            m->SetUp(contact->normal);
            m->SetPos(contact->position);
            blood->SetTMLocalToWorld(*m);
        }
    } else if (thrown) {
        if (!CGrenadeResponseBehavior::IsBeingHandled(thrown)) {
            if (g_bInMultiplayerMode)
                g_pDirectHitNode = (ISceneNode *)this;
            thrown->Explode();
        }
    }
}

CThrownObject *CreateSpecialThrownObject(TriggerObject *, int, int);

int CSoldierObject::EjectHelmet(CBullet *bullet, const CCollision &) {
    int stopped = 1;
    int slot = GetAttachPoint("head");
    if (slot == -1 || !attachSlots[slot].active)
        return 0;
    int type = script->nativeObject->GetChildType();
    CThrownObject *helmet = CreateSpecialThrownObject(0, type, -1);
    if (!helmet)
        return 0;
    DetachMesh("head");
    if (!CStaticObjectFactory::DoesHelmetTypeStopBullets(type)) {
        helmet->impactSound = 2;
        stopped = 0;
    } else {
        helmet->impactSound = 1;
    }
    CMatrix world = transform;
    SetHelmetTransform(helmet, world, *attachSlots[slot].matrix);
    CVector3 velocity;
    bullet->GetVelocity(velocity);
    velocity *= MathFunRandomReal(0.002f, 0.01f);
    velocity.z = MathFunRandomReal(0.005f, 0.065f);
    helmet->SetVelocity(velocity);
    helmet->BeginUpdate(1.0f);
    return stopped;
}

int CSoldierObject::EjectHelmet(CVector3 &velocity) {
    int stopped = 1;
    int slot = GetAttachPoint("head");
    if (slot == -1 || !attachSlots[slot].active)
        return 0;
    int type = script->nativeObject->GetChildType();
    CThrownObject *helmet = CreateSpecialThrownObject(0, type, -1);
    if (!helmet)
        return 0;
    if (!CStaticObjectFactory::DoesHelmetTypeStopBullets(type))
        stopped = 0;
    CMatrix world = transform;
    SetHelmetTransform(helmet, world, *attachSlots[slot].matrix);
    velocity *= MathFunRandomReal(0.002f, 0.01f);
    velocity.z = MathFunRandomReal(0.005f, 0.065f);
    helmet->SetVelocity(velocity);
    helmet->BeginUpdate(1.0f);
    DetachMesh("head");
    return stopped;
}

void CSoldierObject::GetBulletEmitterMatrix(CMatrix &out) {
    if (emitterActive && attachSlots[emitterSlot].active) {
        out = transform;
        const CMatrix *emitter = &emitterMatrix;
        const CMatrix *point = attachSlots[emitterSlot].matrix;
        CMatrix::s_TempMat = out;
        out.Multiply(*point, CMatrix::s_TempMat);
        CMatrix::s_TempMat = out;
        out.Multiply(*emitter, CMatrix::s_TempMat);
    } else {
        out = defaultEmitterMatrix;
    }
}

int CSoldierObject::FireWeapon(int slot, const CVector3 &, const CVector3 &aim, float amount, bool blind) {
    // The warning checks the current slot. The shot itself goes to the requested slot.
    if (!weapons[currentWeaponSlot]) {
        CVector3 p;
        script->nativeObject->GetPosition(p);
        DebugMsg("WEAPON WARNING WEAPON WARNING WEAPON WARNING\n");
        DebugMsg("WEAPON WARNING WEAPON WARNING WEAPON WARNING\n");
        DebugMsg("WEAPON WARNING WEAPON WARNING WEAPON WARNING\n");
        DebugMsg("A person is trying to fire a weapon from script although the person's property\n");
        DebugMsg("data says that the person is not supposed to have a weapon!!\n");
        DebugMsg("Persons Class: %s", script->scriptClass->name);
        DebugMsg("Persons Trigger Location: x: %d, y: %d, z: %d\n", (int)p.x, (int)p.y, (int)GetZ(p));
        return 0;
    }
    if (emitterActive) {
        CMatrix emitter;
        weapons[currentWeaponSlot]->muzzleFlashStatus = 1;
        GetBulletEmitterMatrix(emitter);
        CVector3 origin = emitter.GetPos();
        CVector3 forward = emitter.GetFront();
        Normalize(forward);
        CVector3 direction(aim);
        Normalize(direction);
        direction.Constrain(forward, 0.9848f);
        weapons[slot]->direction = direction;
        weapons[slot]->position = origin;
        weapons[slot]->field_24 = blind;
        weapons[slot]->Shoot((EWeaponShootType)3, amount, -1.0f);
        return 1;
    } else {
        CMatrix joint = JointMatrices()[fireJoint];
        CVector3 origin = joint.GetPos();
        TransformPoint(origin, transform);
        CVector3 direction(aim);
        Normalize(direction);
        CVector3 forward;
        GetForward(forward);
        Normalize(forward);
        direction.Constrain(forward, 0.766f);
        weapons[slot]->direction = direction;
        weapons[slot]->position = origin;
        weapons[slot]->field_24 = blind;
        weapons[slot]->Shoot((EWeaponShootType)3, amount, -1.0f);
        return 1;
    }
}

int CSoldierObject::FireCurrentWeapon(float amount, EFireMethod method) {
    CVector3 target, origin, direction;
    int index = currentWeaponSlot;
    CWeapon *weapon = weapons[index];
    if (Reloading(weapon) && weapon) {
        weapon->DoneReloading();
        weapons[index]->AddAmo(20);
    }
    CMatrix emitter;
    GetBulletEmitterMatrix(emitter);
    bool blind = false;
    origin = emitter.GetPos();
    if (aiObject->targeting.HasValidTarget()) {
        aiObject->targeting.GetModifiedTargetPosition(target);
        Subtract(direction, target, origin);
        if (method == 1 && aiObject)
            blind = aiObject->targeting.DoBlindFire();
    } else {
        direction = emitter.GetFront();
    }
    int result = FireWeapon(currentWeaponSlot, origin, direction, amount, blind);
    if (result)
        aiObject->targeting.alerted = 1;
    return result;
}

int CSoldierObject::FireMMG(CStaticObject *gun) {
    CVector3 target;
    aiObject->targeting.GetTargetGuessPosition(target);
    int index = currentWeaponSlot;
    CWeapon *weapon = weapons[index];
    if (Reloading(weapon) && weapon) {
        weapon->DoneReloading();
        weapons[index]->AddAmo(20);
    }
    CAttachableObject::AttachMesh *mesh = *(CAttachableObject::AttachMesh **)gun->model;
    int n = mesh->nodeCount;
    CAttachableObject::AttachMesh::Node *node = mesh->nodes;
    CMatrix emitter;
    emitter = gun->transform;
    for (int i = 0; i < n; i++, node++) {
        if (node->id == 0xe6e804d5) {
            PreMultiply(emitter, node->matrix);
            break;
        }
    }

    const float limit = 0.9848f;
    CVector3 origin = emitter.GetPos();
    CVector3 forward = emitter.GetFront();
    CVector3 delta;
    Subtract(delta, target, origin);
    CVector3 direction(delta);
    float length = sqrtf(direction.LengthSquared());
    if (length != 0.0f)
        direction *= 1.0f / length;
    float dot = forward.x * direction.x + forward.y * direction.y + forward.z * direction.z;
    // Both negative and unordered dot products fail this check.
    if (!(dot >= 0.0f))
        return 0;
    if (!(dot >= limit)) {
        float maxAngle = acosf(limit);
        float angle = acosf(dot);
        float denominator = sinf(angle);
        float a = sinf(angle - maxAngle) / denominator;
        float b = sinf(maxAngle) / denominator;
        forward *= a;
        direction.x = direction.x * b + forward.x;
        direction.y = direction.y * b + forward.y;
        direction.z = direction.z * b + forward.z;
    }
    otherWeapon->direction = direction;
    otherWeapon->position = origin;
    otherWeapon->Shoot((EWeaponShootType)3, 0.0f, -1.0f);
    mountedGun = gun;
    mmgFired = 1;
    aiObject->targeting.alerted = 1;
    return 1;
}

// An active slot with this name, or else the first free slot, which takes the name.
int CSoldierObject::GetAttachPoint(const char *name) {
    for (int i = 0; i < 8; i++) {
        if (attachSlots[i].name && strcasecmp(attachSlots[i].name, name) == 0 && attachSlots[i].active)
            return i;
    }
    for (int j = 0; j < 8; j++) {
        if (!attachSlots[j].active) {
            attachSlots[j].name = name;
            return j;
        }
    }
    return -1;
}

int CSoldierObject::AttachObject(int crc, char *name, int nodeId) {
    const CMatrix *point = (const CMatrix *)skeleton.FindAttachPoint(name);
    int i = GetAttachPoint(name);
    if (attachSlots[i].active)
        return 0;
    CStaticObject *object = CStaticObjectFactory::AllocateStaticObject(crc, -1, 0);
    attachSlots[i].object = object;
    attachSlots[i].keepObject = 0;
    attachSlots[i].active = 1;
    attachSlots[i].owned = 1;
    attachSlots[i].addToScene = 0;
    CAttachableObject::AttachMesh **meshes = ((CAttachableObject *)object)->Mesh();
    attachSlots[i].matrix = point;
    attachSlots[i].hasInverse = 0;
    if (nodeId) {
        CAttachableObject::AttachMesh *mesh = *meshes;
        int count = mesh->nodeCount;
        CAttachableObject::AttachMesh::Node *node = mesh->nodes;
        for (int j = 0; j < count; j++, node++) {
            if (node->id == nodeId) {
                attachSlots[i].inverse.Inverse(node->matrix);
                attachSlots[i].hasInverse = 1;
                break;
            }
        }
    }
    return 1;
}

ISceneNode *CSoldierObject::GetAttachedObjectAt(char *name) {
    int i = GetAttachPoint(name);
    if (i == -1 || !attachSlots[i].active || attachSlots[i].keepObject)
        return 0;
    return attachSlots[i].object;
}

int CSoldierObject::AttachObject(CStaticObject *object, char *name, int nodeId) {
    if (!object)
        return 0;
    int i = GetAttachPoint(name);
    if (i == -1 || attachSlots[i].active)
        return 0;
    attachSlots[i].object = object;
    attachSlots[i].active = 1;
    attachSlots[i].keepObject = 0;
    attachSlots[i].owned = 0;
    CAttachableObject::AttachMesh **meshes = ((CAttachableObject *)object)->Mesh();
    const CMatrix *point = (const CMatrix *)skeleton.FindAttachPoint(name);
    if (point) {
        attachSlots[i].matrix = point;
        attachSlots[i].hasInverse = 0;
    } else {
        attachSlots[i].active = 0;
        attachSlots[i].object = 0;
        return 0;
    }
    if (nodeId) {
        CAttachableObject::AttachMesh *mesh = *meshes;
        int count = mesh->nodeCount;
        CAttachableObject::AttachMesh::Node *node = mesh->nodes;
        for (int j = 0; j < count; j++, node++) {
            if (node->id == nodeId) {
                attachSlots[i].inverse.Inverse(node->matrix);
                attachSlots[i].hasInverse = 1;
                break;
            }
        }
    }
    if (g_scene.IsNodeInScene(object)) {
        attachSlots[i].addToScene = 1;
        g_scene.Remove(*object);
    } else {
        attachSlots[i].addToScene = 0;
    }
    return 1;
}

CStaticObject *CSoldierObject::DetachObject(char *name) {
    int slot = GetAttachPoint(name);
    if (slot < 0)
        return 0;
    CStaticObject *object = attachSlots[slot].object;
    if (object) {
        if (attachSlots[slot].addToScene == 1)
            g_scene.Add(*object, 0);
        if (attachSlots[slot].owned) {
            CStaticObjectFactory::DeallocateStaticObject(attachSlots[slot].object);
            object = 0;
        }
    }
    attachSlots[slot].object = 0;
    attachSlots[slot].active = 0;
    attachSlots[slot].addToScene = 0;
    attachSlots[slot].owned = 0;
    if (emitterSlot == slot)
        emitterActive = 0;
    return object;
}

int CSoldierObject::AttachMesh(CStaticMesh *staticMesh, char *name, int nodeId) {
    if (!staticMesh)
        return 0;
    int i = GetAttachPoint(name);
    if (i == -1 || attachSlots[i].active)
        return 0;
    attachSlots[i].object = (CStaticObject *)staticMesh;
    attachSlots[i].owned = 0;
    attachSlots[i].keepObject = 1;
    attachSlots[i].active = 1;
    const CMatrix *point = (const CMatrix *)skeleton.FindAttachPoint(name);
    if (point) {
        attachSlots[i].matrix = point;
        attachSlots[i].hasInverse = 0;
    } else {
        attachSlots[i].matrix = 0;
        attachSlots[i].active = 0;
        attachSlots[i].object = 0;
        return 0;
    }
    if (nodeId) {
        CAttachableObject::AttachMesh *mesh = *(CAttachableObject::AttachMesh **)staticMesh;
        int count = mesh->nodeCount;
        CAttachableObject::AttachMesh::Node *node = mesh->nodes;
        for (int j = 0; j < count; j++, node++) {
            if (node->id == nodeId) {
                attachSlots[i].inverse.Inverse(node->matrix);
                attachSlots[i].hasInverse = 1;
                break;
            }
        }
    }
    return 1;
}

CStaticMesh *CSoldierObject::DetachMesh(char *name) {
    int i = GetAttachPoint(name);
    if (i < 0)
        return 0;
    CStaticMesh *mesh = (CStaticMesh *)attachSlots[i].object;
    attachSlots[i].object = 0;
    attachSlots[i].active = 0;
    attachSlots[i].owned = 0;
    return mesh;
}

void CSoldierObject::SetHelmetOffset(const CVector3 &) {
    GetAttachPoint("head");
}

int CSoldierObject::GetAttachPointMatrix(char *name, CMatrix *out) {
    const CMatrix *point = (const CMatrix *)skeleton.FindAttachPoint(name);
    if (!point)
        return 0;
    *out = *point;
    return 1;
}

void CSoldierObject::OnSwordDraw() {
    if (aiObject)
        aiObject->sword.SetSwordDrawn(true);
    mesh->Hide("M008_GMJswordShape");
}

void CSoldierObject::OnSwordSheath() {
    if (aiObject)
        aiObject->sword.SetSwordDrawn(false);
    mesh->Show("M008_GMJswordShape");
}

void CSoldierObject::SetBulletEmitter(CStaticObject *object, char *name) {
    int flash = (int)weapons[currentWeaponSlot]->muzzleFlash;
    if (!flash) {
        emitterActive = flash;
        return;
    }
    int i = GetAttachPoint(name);
    if (i < 0 || !attachSlots[i].active)
        return;
    CAttachableObject::AttachMesh *mesh = *((CAttachableObject *)object)->Mesh();
    int j = 0;
    int emitterNode = 0xe6e804d5;
    int count = mesh->nodeCount;
    if (count > 0) {
        CAttachableObject::AttachMesh::Node *node = mesh->nodes;
        for (; j < count; j++, node++) {
            if (node->id == emitterNode) {
                emitterSlot = i;
                emitterMatrix.Ident();
                if (attachSlots[i].hasInverse)
                    PreMultiply(emitterMatrix, attachSlots[i].inverse);
                CMatrix::s_TempMat = emitterMatrix;
                emitterMatrix.Multiply(node->matrix, CMatrix::s_TempMat);
                emitterActive = 1;
                break;
            }
        }
        if (j >= count) {
            emitterSlot = 0;
            emitterActive = 0;
        }
    }
}

void CSoldierObject::FadeOut(float duration) {
    fade.StartFadeOut(duration, 0.5f);
    velocity.Zero();
}

float CSoldierObject::FadeValue() const { return fade.FadeValue(); }

void CSoldierObject::GetAimTarget(CVector3 &out) const {
    if (g_bInMultiplayerMode) {
        out = aiObject->targeting.lastSeenPosition;
        return;
    }
    aiObject->targeting.GetAdjustedAimTargetPosition(out);
    CVector3 offset(-0.15f, 0.0f, -0.15f);
    RotateVector(offset, transform);
    CVector3 delta(out);
    delta -= transform.GetPos();
    float distance = sqrtf(delta.LengthSquared());
    if (!(distance >= 2.0f))
        distance = 2.0f;
    offset *= 2.0f / distance;
    out += offset;
}

void CSoldierObject::EnableAimModifier(bool enabled) {
    aimModifier.SetEnabled(enabled);
    if (enabled)
        aiObject->targeting.aimDirty = 1;
    else
        aiObject->targeting.aimDirty = enabled;
}

void CSoldierObject::EnablePropAimModifier(bool enabled) {
    propAimModifier.SetEnabled(enabled);
    if (enabled)
        aiObject->targeting.aimDirty = 1;
    else
        aiObject->targeting.aimDirty = enabled;
}

void CSoldierObject::ResumeAimModifier() {
    aimModifier.active = 0;
    aiObject->targeting.aimDirty = 1;
}

void CSoldierObject::ResumePropAimModifier() {
    propAimModifier.active = 0;
    aiObject->targeting.aimDirty = 1;
}

void CSoldierObject::SetHeadTrackPlayer(bool enabled) {
    headTrackModifier.SetEnabled(enabled);
    headTrackPlayer = enabled;
}

void CSoldierObject::SetHeadTrans(bool enabled) {
    if (headTransState <= 1)
        headTransState = enabled;
    else if (headTransState == 2 && !enabled)
        headTransState = 3;
}

void CSoldierObject::EnableSkeletalPartition(Partition partition) {
    switch (partition) {
    case Partition3:
        choreographer.Enable(&m_partitionLower);
        break;
    case Partition2:
        choreographer.Enable(&m_partitionUpper);
        break;
    }
}

void CSoldierObject::DisableSkeletalPartition(Partition partition) {
    switch (partition) {
    case Partition3:
        choreographer.Disable(&m_partitionLower);
        break;
    case Partition2:
        choreographer.Disable(&m_partitionUpper);
        break;
    }
}

void CSoldierObject::BindHeadMesh(EALA::Resource::Pointer<EALA::Character::Mesh> mesh) { headMesh = mesh; }

void CSoldierObject::Destroy() {
    if (script && script->gameObject)
        script->gameObject->Destroy();
}

void CSoldierObject::SpecifyTurnAngle(float angle) {
    turnAnglePending = 1;
    turnAngle = angle;
}

float CSoldierObject::GetLipsynchBlendWeight() {
    void *mutex = lipsyncMutex.storage;
    MUTEX_lock(mutex);
    float weight = lipsyncBlendWeight;
    MUTEX_unlock(mutex);
    return weight;
}

void CSoldierObject::SetLipsynchBlendWeight(float weight) {
    if (weight < 0.0f)
        weight = 0.0f;
    else if (!(weight <= 1.0f))
        weight = 1.0f;
    void *mutex = lipsyncMutex.storage;
    MUTEX_lock(mutex);
    lipsyncBlendWeight = weight;
    MUTEX_unlock(mutex);
}

long long MathFunGetRandomPercent();

float CSoldierObject::GetValue(const char *name) {
    BSGO_Soldier::ScriptData *data = (BSGO_Soldier::ScriptData *)GetScriptObject()->gameObject->GetScriptData();
    if (!strcmp(name, "TargetPanAngle")) {
        CVector3 position, target, right;
        GetPosition(position);
        aiObject->targeting.GetTargetGuessPosition(target);
        target -= position;
        GetRightward(right);
        float yaw = MathFunAtan2F(-right.y, right.x);
        float angle = MathFunNormalizeAngleNegativePiToPi(MathFunAtan2F(target.x, target.y) - yaw);
        angle *= 57.2957763671875f;
        if (!(angle <= 44.5f))
            angle = 44.5f;
        if (!(angle >= -44.5f))
            angle = -44.5f;
        return angle * (1.0f / 45.0f);
    }
    if (!strcmp(name, "TargetPitchAngle")) {
        CVector3 position, right, forward, target;
        GetPosition(position);
        GetRightward(right);
        GetForward(forward);
        aiObject->targeting.GetTargetGuessPosition(target);
        float angle = -MathFunGetTiltAngleDiffNoRoll(&position, &target, &right, &forward);
        angle *= 57.2957763671875f;
        if (!(angle <= 44.5f))
            angle = 44.5f;
        if (!(angle >= -44.5f))
            angle = -44.5f;
        return angle * (1.0f / 45.0f);
    }
    if (!strcmp(name, "TurnAngle")) {
        if (turnAnglePending) {
            turnAnglePending = 0;
            return fmodf(turnAngle, 3.14159274f);
        }
        CVector3 right, target, position;
        if (aiObject->targeting.GetTargetGuessPosition(target)) {
            GetPosition(position);
            target -= position;
            GetRightward(right);
            float yaw = MathFunAtan2F(-right.y, right.x);
            return MathFunNormalizeAngleNegativePiToPi(MathFunAtan2F(target.x, target.y) - yaw);
        }
        return 0.0f;
    }
    if (!strcmp(name, "TurnAngleStored"))
        return data->storedTurnAngle;
    if (!strcmp(name, "NeedTurnToMovepoint")) {
        CVector3 position;
        GetPosition(position);
        if (position.DistanceSquared(moveTarget) < 0.25f)
            return 0.0f;
        float angle = MoveAngle(this);
        return (angle > 0.261799425f || angle < -0.261799425f) ? 1.0f : 0.0f;
    }
    if (!strcmp(name, "TurnAngleTowardMovePoint") || !strcmp(name, "TurnAngleToMovePoint"))
        return MoveAngle(this);
    if (!strcmp(name, "LipsynchBlendWeight"))
        return GetLipsynchBlendWeight();
    if (!strcmp(name, "CheckBackAway")) {
        long long chance = MathFunGetRandomPercent();
        if (data->canEvade && MathFunTestPercent(chance, 80) &&
            !(aiObject->targeting.GetDistanceToTargetSquaredXYZReal() >= 5.0f) &&
            aiObject->PerformCollisionTest((ECollisionTestDirection)4, 2.5f,
                                                         (CAIObject::ECollisionTestStyle)3) != 0.0f)
            return 1.0f;
        return 0.0f;
    }
    // The caller must supply an AI object when the dodge reaches the collision test.
    if (!strcmp(name, "DoDodgeLeft") || !strcmp(name, "DoDodgeRight")) {
        if (!data->canEvade || (aiObject && aiObject->GetBehaviorCapability(Capability10)))
            return 0.0f;
        float chance;
        switch (data->dodgeLevel) {
        case 0:
        default:
            chance = 33.0f;
            break;
        case 1:
            chance = 66.0f;
            break;
        case 2:
            chance = 99.0f;
            break;
        }
        if (!(MathFunRandomReal(0.0f, 100.0f) >= chance)) {
            ECollisionTestDirection dir = (ECollisionTestDirection)2;
            if (!strcmp(name, "DoDodgeLeft"))
                dir = (ECollisionTestDirection)6;
            if (aiObject->PerformCollisionTest(dir, 1.0f, (CAIObject::ECollisionTestStyle)3) == -1.0f &&
                aiObject->IsNearbyPositionOnAStarMesh(dir, 1.0f))
                return 1.0f;
        }
        return 0.0f;
    }
    if (!strcmp(name, "CollisionTestLeft")) {
        if (aiObject->PerformCollisionTest((ECollisionTestDirection)6, 1.0f,
                                                        CAIObject::CollisionTestStyleDefault) == -1.0f)
            return 1.0f;
        return 0.0f;
    }
    if (!strcmp(name, "CollisionTestRight")) {
        if (aiObject->PerformCollisionTest((ECollisionTestDirection)2, 1.0f,
                                                        CAIObject::CollisionTestStyleDefault) == -1.0f)
            return 1.0f;
        return 0.0f;
    }
    if (!strcmp(name, "NeedToReload"))
        return data->needToReload;
    if (!strcmp(name, "BoltAction"))
        return data->weaponAction == 2 ? 1.0f : 0.0f;
    if (!strcmp(name, "Japanese")) {
        if (japanese)
            return 1.0f;
        return 0.0f;
    }
    if (!strcmp(name, "MoveType"))
        return (unsigned int)locomotionType;
    return aiObject->GetAIValueByName(name);
}

void CSoldierObject::OnLocomotionEnd() {}

int CSoldierObject::SetAnimationState(const char *name, int value, Partition partition) {
    if (!name)
        return 1;
    switch (partition) {
    case Partition3: {
        lowerState.event = value;
        lowerState.owner = this;
        choreographer.SetState(name, &lowerState, 0.25f, &m_partitionLower);
        choreographer.Enable(&m_partitionLower);
        break;
    }
    case Partition2: {
        upperState.event = value;
        upperState.owner = this;
        choreographer.SetState(name, &upperState, 0.25f, &m_partitionUpper);
        choreographer.Enable(&m_partitionUpper);
        break;
    }
    default:
        stateTask.event = value;
        stateTask.owner = this;
        choreographer.SetState(name, &stateTask, 0.25f, 0);
        break;
    }
    return 0;
}

int CSoldierObject::SetAnimationState(const char *name, int value) {
    choreographer.Disable(&m_partitionLower);
    choreographer.Disable(&m_partitionUpper);
    return CAnimObject::SetAnimationState(name, value);
}

int CSoldierObject::SetAnimationState(const char *name, EALA::Task *task) {
    choreographer.Disable(&m_partitionLower);
    choreographer.Disable(&m_partitionUpper);
    return CAnimObject::SetAnimationState(name, task);
}

int CSoldierObject::LineAlmostCollided(CBullet *bullet) const {
    bool friendly = false;
    if (bullet) {
        if (bullet->GetFiredBy() && bullet->GetFiredBy()->AsSoldierObject() &&
            !IsEnemy(this, bullet->GetFiredBy()->AsSoldierObject()))
            friendly = true;
        else if (bullet->GetFiredBy() && bullet->GetFiredBy()->AsPlayerObject() &&
                 !AreEnemyTeams(aiObject->team, 1))
            friendly = true;
    }
    BSRegisterTimerEvent(5, 50, script, (void *)friendly, TIMER_KEEP_EARLIER);
}

void CSoldierObject::SerializeSaveData() {
    BSObject *script = GetScriptObject();
    BSGO_Soldier::ScriptData *data = (BSGO_Soldier::ScriptData *)script->gameObject->GetScriptData();
    g_GameSettings.SerializeValue(data->hitPoints);
    g_GameSettings.SerializeValue(data->value3c, 32);
    g_GameSettings.SerializeValue((bool &)canBePushed);
    unsigned int id = collisionId;
    g_GameSettings.SerializeValue(id, 8);
    collisionId = (EClsnId)id;
    g_GameSettings.SerializeValue(data->hasGag, 1);
    if (data->hasGag) {
        g_GameSettings.SerializeValue(data->gag, 32);
        g_GameSettings.SerializeValue(data->gagType, 8);
        int value = data->value50;
        g_GameSettings.SerializeValue(value, 3);
        data->value50 = value;
    }
    // Read the flag again after the script values have been serialized.
    if (data->hasGag) {
        COORD3 position = *(COORD3 *)savedGagState;
        g_GameSettings.SerializeValue(position.x);
        g_GameSettings.SerializeValue(position.y);
        g_GameSettings.SerializeValue(position.z);
        float rotation = savedGagTime;
        g_GameSettings.SerializeValue(rotation);
        *(COORD3 *)savedGagState = position;
        savedGagTime = rotation;
        if (g_GameSettings.SerializingIn()) {
            EALA::Character::ChoreographerClient *client = this;
            client->SetPosition(position);
            client->SetRotation(rotation);
        }
    } else {
        EALA::Character::ChoreographerClient *client = this;
        COORD3 position = client->GetPosition();
        g_GameSettings.SerializeValue(position.x);
        g_GameSettings.SerializeValue(position.y);
        g_GameSettings.SerializeValue(position.z);
        float rotation = client->GetRotation();
        g_GameSettings.SerializeValue(rotation);
        client->SetPosition(position);
        client->SetRotation(rotation);
    }
    if (g_GameSettings.SerializingIn())
        data->value4c = 1;

    ISceneNode *weapon = (ISceneNode *)weapons[currentWeaponSlot];
    ISceneNode *prop = GetAttachedObjectAt("JO_prop");
    bool hasWeapon = weapon != 0;
    bool hasProp = prop != 0;
    bool drawWeapon = hasWeapon && weapon->IsDrawEnabled();
    bool drawProp = hasProp && prop->IsDrawEnabled();
    g_GameSettings.SerializeValue(hasWeapon);
    g_GameSettings.SerializeValue(hasProp);
    if (hasWeapon)
        g_GameSettings.SerializeValue(drawWeapon);
    if (hasProp)
        g_GameSettings.SerializeValue(drawProp);
    if (g_GameSettings.SerializingIn()) {
        if (weapon)
            weapon->SetDrawEnabled(drawWeapon);
        if (prop)
            prop->SetDrawEnabled(drawProp);
    }

    CAIObject *ai = GetAIObject();
    SaveBehavior(ai, (EBehaviorType)1);
    SaveBehavior(ai, (EBehaviorType)2);
    SaveBehavior(ai, (EBehaviorType)3);
    SaveBehavior(ai, (EBehaviorType)4);
    SaveBehavior(ai, (EBehaviorType)5);
    SaveBehavior(ai, (EBehaviorType)6);
    SaveBehavior(ai, (EBehaviorType)7);
    SaveBehavior(ai, (EBehaviorType)8);
    SaveBehavior(ai, (EBehaviorType)9);
    SaveBehavior(ai, (EBehaviorType)10);
    int team = ai->team;
    g_GameSettings.SerializeValue(team, 3);
    if (g_GameSettings.SerializingIn()) {
        ai->team = team;
        if (GetScriptObject()->nativeObject->GetInt("Team") != ai->team)
            TriggerScriptEvent(377, (void *)ai->team, false);
    }
}

void CSoldierObject::SetCurrentGag(int gag, int type) {
    currentGag = gag;
    currentGagType = type;
    if (!type)
        SaveGagState();
}

void CSoldierObject::SaveGagState() {
    BSGO_Soldier::ScriptData *data = (BSGO_Soldier::ScriptData *)GetScriptObject()->gameObject->GetScriptData();
    data->gag = currentGag;
    data->gagType = currentGagType;
    EALA::Character::ChoreographerClient *client = this;
    *(COORD3 *)savedGagState = client->GetPosition();
    savedGagTime = client->GetRotation();
}

int CSoldierObject::IsInAnyOtherCompartment(int current) {
    CWorldObject::CompartmentList::iterator it = g_scene.world->compartments.begin();
    CWorldObject::CompartmentList::iterator end = g_scene.world->compartments.end();
    for (; it != CWorldObject::CompartmentList::iterator(end); ++it) {
        if ((*it)->index != current) {
            CCollision collision;
            collision.first = *it;
            collision.second = this;
            if (collision.Test() == 2)
                return 1;
        }
    }
    return 0;
}

int CSoldierObject::EvaluateScript(const char *name, unsigned int value, const char *arg) {
    return LUAEvaluateState(this, name, value, arg);
}

int g_nextLipSyncSoldier = 0;

void CSoldierObject::LipSyncFilterInit(void *filter, int soldier, int channel) {
    if (channel) {
        DebugMsg("<!!!> LIPSYNC: Ignoring channel %d.", channel);
    } else if (filter) {
        LipSyncFilterState *state = (LipSyncFilterState *)filter;
        state->slot = g_nextLipSyncSoldier++;
        if (g_nextLipSyncSoldier > 31)
            g_nextLipSyncSoldier = 0;
        g_lipSyncSoldier[state->slot].Assign((ISubject *)soldier);
    }
}

void CSoldierObject::LipSyncFilterRestore(void *filter) {
    if (filter) {
        unsigned int slot = ((LipSyncFilterState *)filter)->slot;
        if (slot <= 31)
            g_lipSyncSoldier[slot].Assign(0);
    }
}

float g_MaxLipSyncSample = 0.0f;
float g_MaxLipSyncAvg = 0.0f;

int CSoldierObject::LipSyncFilterUpdate(void *filter, int count, void *arg, void *buffer, int) {
    static unsigned int samplesPerUpdate = 2940;
    static float blendScaleFactor = 1.5f;
    LipSyncFilterState *state = (LipSyncFilterState *)filter;
    if (!state || state->slot > 31)
        return count;
    CSoldierObject *soldier = (CSoldierObject *)g_lipSyncSoldier[state->slot].GetSubject();
    if (!soldier)
        return count;
    if (state->input) {
        int result = state->input->update(state->input, count, arg, buffer, state->channel);
        if (result <= 0) {
            soldier->SetLipsynchBlendWeight(0.0f);
            return result;
        }
    }
    const float scale = (1.0f / 32768.0f);
    soldier->lipSyncSamples += count;
    for (int i = 0; i < count; i++) {
        float sample = ((float *)buffer)[i];
        if (sample < 0.0f)
            sample = -sample;
        if (sample > g_MaxLipSyncSample)
            g_MaxLipSyncSample = sample;
        soldier->lipSyncSum += sample;
    }
    if (soldier->lipSyncSamples >= samplesPerUpdate) {
        float average = soldier->lipSyncSum / soldier->lipSyncSamples;
        if (average > g_MaxLipSyncAvg)
            g_MaxLipSyncAvg = average;
        soldier->SetLipsynchBlendWeight(average * (scale * blendScaleFactor));
        soldier->lipSyncSamples = 0.0f;
        soldier->lipSyncSum = 0.0f;
    }
    return count;
}

void *CSoldierObject::GetLipSyncFilterDef() { return &lipSyncFilterDef; }

void CSoldierObject::SetCurrentWeapon(int index, int side, bool detachBoth) {
    CWeapon *current = weapons[currentWeaponSlot];
    if (current)
        current->Update(1.0f, false);
    else {
        currentWeaponSlot = index;
        return;
    }
    currentWeaponSlot = index;
    char *hand;
    int id;
    if (((weapons[index]->properties->field_62 + side) & 1) == 0) {
        hand = "lt_hand";
        id = 0x4c83c769;
    } else {
        hand = "rt_hand";
        id = 0xd58a96d3;
    }
    if (detachBoth) {
        DetachObject("rt_hand");
        DetachObject("lt_hand");
    } else {
        DetachObject(hand);
    }
    AttachObject(weapons[currentWeaponSlot], hand, id);
    if (!g_bInMultiplayerMode)
        ((CAIFilterSoldierObject *)aiDoodad.filter)->UpdateManualUpdateVars();
    SetBulletEmitter(weapons[currentWeaponSlot], hand);
    typedef EALA::Resource::Pointer<EALA::Character::State> StatePointer;
    StatePointer &state = *(StatePointer *)&weapons[currentWeaponSlot]->state;
    typedef EALA::Character::Choreographer Choreographer;
    bool valid = *(void **)&weapons[currentWeaponSlot]->state != 0;
    if (valid)
        choreographer.SetAuthoredTransitionState(state);
    else
        choreographer.SetAuthoredTransitionState(0);
}
