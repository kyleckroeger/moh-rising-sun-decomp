// animplayer.cpp: CAnimatedPlayer, the body other players see in multiplayer. It follows its CPlayerObject, turns to the
// player's heading and answers the animation scripts' questions.
// AI-assisted reconstruction from GR8E69. See docs/PlayerObject.md and docs/research/animation-render-tails.md.
#include "profile.h"
#include <map>
#include "DwiContainers.h"
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "Sphere.h"
#include "VolFrustum.h"
#include "SoldierHands.h"
#include "CRC.h"
#define GAME_ANIMATION_TYPES
#include "PlayerObject.h"
#include "SceneObjects.h"
#include "CharacterShadow.h"
#include "AnimatedVolume.h"
#include "BasisRotation.h"
#include "Box.h"
#include "Bullet.h"
#include "DrawContext.h"
#include "MathFun.h"
#include "ParticleClock.h"
#include "ParticleRecipe.h"
#include "ScriptTimers.h"
#include "StaticObjectFactory.h"
#include "StringCRC.h"
#include "Viewport.h"
#include "Volume.h"
#include <stdlib.h>
#include <string.h>

extern "C" float sqrtf(float);
extern "C" int strcasecmp(const char *, const char *);
extern int g_bInMultiplayerMode;
void *AllocateBoxVolume();
void FreeBoxVolume(void *);
float MathFunNormalizeAngleNegativePiToPi(float);

static inline float fabsf(float x) { return __builtin_fabsf(x); }
static inline void SetCenter(CVolSphere &sphere, const CVector3 &center) { sphere.center = center; }

CAnimatedPlayer::CAnimatedPlayer() {
    player = 0;
}

CAnimatedPlayer::~CAnimatedPlayer() {}

void CAnimatedPlayer::CleanUp() {
    if (localVolumeType0) {
        FreeAnimatedVolume(localVolumeType0);
    }
    if (worldVolumeType0) {
        FreeAnimatedVolume(worldVolumeType0);
    }
    if (localVolumeType3) {
        FreeBoxVolume(localVolumeType3);
    }
    if (worldVolumeType3) {
        FreeBoxVolume(worldVolumeType3);
    }
    RemoveWeapons();
    int slot = GetAttachPoint("head");
    if (slot != -1 && attachSlots[slot].active && !attachSlots[slot].keepObject) {
        CStaticObjectFactory::DeallocateStaticObject(attachSlots[slot].object);
    }
}

static inline void StartExpression(CSoldierObject *soldier) {
    soldier->expression.currentTime = soldier->expression.pendingTime = 0.0f;
    soldier->expression.currentRate = soldier->expression.pendingRate = 0.0f;
    soldier->SetExpression((EExpressionType)4, 1.0f);
}

void CAnimatedPlayer::Init() {
    CAnimObject::Init();
    expression.current = expression.pending = field_f74 = -1;
    expression.currentBlend = expression.pendingBlend = 0.0f;
    StartExpression(this);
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
    SetCollisionId((EClsnId)29);
    groundCheck = 0;
    canBePushed = 0;
    currentWeaponSlot = 0;
    memset(attachSlots, 0, sizeof(attachSlots));
    memset(weapons, 0, sizeof(weapons));
    CAnimatedVolume *volume = new CAnimatedVolume;
    volume->SetRadius(1.2f);
    SetCenter(*volume, CVector3(0.0f, 0.0f, 0.9f));
    volume->unknown_30 = this;
    animatedVolume = volume;
    localVolumeType0 = volume;
    worldVolumeType0 = new CAnimatedVolume;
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
        CVector3 right, front, up, origin;
        GetRightward(right);
        GetForward(front);
        GetUpward(up);
        CMatrix &matrix = defaultEmitterMatrix;
        matrix.SetRight(right);
        matrix.SetFront(front);
        matrix.SetUp(up);
        GetPosition(origin);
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
    CCharacterShadow *characterShadow = &shadow;
    characterShadow->SetShadowCaster(this);
    characterShadow->scale = 1.0f;
    headTrackPlayer = 0;
    field_1078 = 0;
    field_107c = 0;
    nonVisDestructDisabled = 0;
    field_338 = 0;
    mmgFired = 0;
    hitTimer = 0.0f;
    mountedGun = 0;
    otherWeapon = 0;
    hitCount = 0;
    headTransState = 0;
    field_1110.Zero();
    const EALA::Character::Skeleton *bones = GetSkeleton();
    fireJoint = bones->FindJoint("JO_gun");
    propJoint = bones->FindJoint("JO_prop");
    aimModifier.Init(bones->GetAnimSkeleton(), 6.0f, 0.43633196f,
                     bones->FindJoint("JO_lumbar1"), bones->FindJoint("JO_thoracic"), bones->FindJoint("JO_aim"));
    choreographer.AddPoseModifier(&aimModifier);
    aimModifier.SetEnabled(true);
    turnAnglePending = 0;
    turnAngle = 0.0f;
    if (!m_partitionLower.Initialized()) {
        m_partitionLower.Initialize(&skeleton, 1, false);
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
        m_partitionUpper.Initialize(&skeleton, 0, false);
        m_partitionUpper = ~m_partitionLower;
    }
    player = 0;
    flocoRate = 0.0f;
    flocoCount = 0;
    field_1620.Ident();
}

void CAnimatedPlayer::InitAI() {}

static inline void SetCross(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    CVector3 r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    out.x = r.x;
    out.y = r.y;
    out.z = r.z;
}

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (length != 0.0f) {
        float scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
    }
}

static inline float DotOf(const CVector3 &a, const CVector3 &b) {
    float sum = a.x * b.x + a.y * b.y;
    sum += a.z * b.z;
    return sum;
}

void CAnimatedPlayer::HandleBulletCollision(CBullet *bullet, const CCollision &collision) {
    if (bullet->AsProjectile()) {
        const SClsnContact *contact = collision.contacts;
        IParticleSystem *blood = CPSManager::Create(GetStringCRC("EnemyHit"), true, (eParticleSystem)0);
        if (blood) {
            CMatrix matrix(1);
            CVector3 right, front;
            CVector3 axis(1.0f, 0.0f, 0.0f);
            if (!(fabsf(DotOf(contact->normal, axis)) > 0.9999f)) {
                SetCross(front, contact->normal, axis);
                Normalize(front);
                SetCross(right, front, contact->normal);
                Normalize(right);
            } else {
                CVector3 up(0.0f, 0.0f, 1.0f);
                SetCross(right, contact->normal, up);
                Normalize(right);
                SetCross(front, contact->normal, right);
                Normalize(front);
            }
            matrix.SetRight(right);
            matrix.SetFront(front);
            matrix.SetUp(contact->normal);
            matrix.SetPos(contact->position);
            blood->SetTMLocalToWorld(matrix);
        }
    }
    ((ISceneNode *)player)->HandleBulletCollision(bullet, collision);
}

void CAnimatedPlayer::Draw(CDrawContext &context) {
    if (context.viewport->view != *(const int *)&player->viewWordHigh) CSoldierObject::Draw(context);
}

void CAnimatedPlayer::UpdateAnimation(float elapsed) { CAnimObject::UpdateAnimation(elapsed); }

void CAnimatedPlayer::SetPlayer(CPlayerObject *value) { player = value; }

void CAnimatedPlayer::SetFlocoParams(float rate, int count) {
    flocoRate = rate;
    flocoCount = count;
}

void CAnimatedPlayer::GetFlocoParams(float &rate, int &count) {
    rate = flocoRate;
    count = flocoCount;
}

IVolume *CAnimatedPlayer::GetLocalBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return localVolumeType3;
    case 0:
    case 1:
    case 2:
        return localVolumeType0;
    case 4:
        return 0;
    default:
        return 0;
    }
}

IVolume *CAnimatedPlayer::GetWorldBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return worldVolumeType3;
    case 0:
    case 1:
    case 2:
        return worldVolumeType0;
    case 4:
        return 0;
    default:
        return 0;
    }
}

void CAnimatedPlayer::UpdateLocalBoundingVolume(ISceneNode::EVolumeType type, const CVector3 &min, const CVector3 &max) {
    if (type == 3) ((CVolBox *)localVolumeType3)->SetCorners(min, max);
}


static inline void SetScaled(CVector3 &r, const CVector3 &v, float s) {
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
}

static inline void SetLerp(CVector3 &r, const CVector3 &a, const CVector3 &b, float t) {
    float ax = a.x, ay = a.y, az = a.z;
    r.x = (b.x - ax) * t + ax;
    r.y = (b.y - ay) * t + ay;
    r.z = (b.z - az) * t + az;
}

static inline void PostMultiply(CMatrix &m, const CMatrix &o) {
    CMatrix::s_TempMat = m;
    m.Multiply(CMatrix::s_TempMat, o);
}

void CAnimatedPlayer::BeginUpdate(float dt) {
    CAnimObject::BeginUpdate(dt);
    previousPosition = transform.GetPos();
    yawCopy = yaw;
    CMatrix bone(JointMatrices()[1]);
    committedRotation.SetFromMatrix(bone);
    committedOffset = bone.GetPos();
    velocity.Zero();
}

void CAnimatedPlayer::AttemptUpdate(float dt) {
    CAnimObject::AttemptUpdate(dt);
    CVector3 move;
    SetScaled(move, velocity, dt);
    CMatrix bone(JointMatrices()[1]);
    CQuaternion rotation;
    rotation.SetFromMatrix(bone);
    CVector3 position = bone.GetPos();
    SetLerp(pendingOffset, committedOffset, position, dt);
    pendingRotation.Slerp(rotation, committedRotation, dt);
    pendingRotation.GetMatrix(bone);
    bone.SetPos(pendingOffset);
    if (!attached) {
        float angle = 0.0f;
        yaw = angle;
        transform.BuildRotZ(angle);
        transform.SetPos(previousPosition);
        transform.Translate(move);
    } else if (attachedToLocation) {
        transform = attachLocation;
    }
    if (localVolumeType0) {
        PostMultiply(bone, transform);
        {
            CVector3 origin(0.0f, 0.0f, 0.0f);
            animatedVolume->center = origin;
        }
        worldVolumeType0->TransformedCopy(*localVolumeType0, bone);
        CVector3 minimum, maximum;
        worldVolumeType0->GetExtents(minimum, maximum);
        extentMinX->value = minimum.x;
        extentMinY->value = minimum.y;
        extentMaxX->value = maximum.x;
        extentMaxY->value = maximum.y;
    } else {
        CVector3 location;
        GetPosition(location);
        extentMinX->value = location.x;
        extentMinY->value = location.y;
        extentMaxX->value = location.x;
        extentMaxY->value = location.y;
    }
    onGround = 0;
    constraints.first.clear();
    constraints.second.clear();
    constraints.actors.clear();
    CWeapon *current = player->GetCurrentWeapon();
    if (player->flags.headingOverride) shadow.enabled = 0;
    else shadow.enabled = 1;
    if (current) {
        int slot = currentWeaponSlot;
        if (weapons[slot]) {
            if (player->flags.headingOverride) {
                weapons[slot]->muzzleFlashStatus = 0;
                if (!g_bInMultiplayerMode) ((ISceneNode *)weapons[currentWeaponSlot])->SetDrawEnabled(false);
            } else {
                weapons[slot]->muzzleFlashStatus = current->GetMuzzleFlashStatus();
            }
        }
    }
}

void CAnimatedPlayer::CommitUpdate() { CAnimObject::CommitUpdate(); }

void CAnimatedPlayer::PostUpdate(float dt) {
    if (!g_bInMultiplayerMode || !player->pathBits.meleeImmune) {
        if (!(flocoRate >= 0.001f)) {
            float heading = player->GetHeading();
            float base = flocoHeading;
            float delta = MathFunNormalizeAngleNegativePiToPi(heading - base);
            float distance = fabsf(delta);
            if (distance > 0.7853982f || turnAnglePending) {
                if (!turnAnglePending) {
                    turnAnglePending = 1;
                    BSObjectTriggerEvent(script, 299, 0, 0, false);
                }
                float direction;
                if (!(delta >= 0.0f)) direction = -1.0f;
                else direction = 1.0f;
                base += direction * (dt * 0.03926991f);
                if (!(distance <= 0.7853982f)) base += (distance - 0.7853982f) * direction;
                if (!(MathFunNormalizeAngleNegativePiToPi(heading - base) * direction >= 0.0f)) {
                    base = heading;
                    BSObjectTriggerEvent(script, 300, 0, 0, false);
                    turnAnglePending = 0;
                }
                flocoHeading = base;
            }
        } else {
            BSObjectTriggerEvent(script, 300, 0, 0, false);
            turnAnglePending = 0;
            flocoHeading = player->GetHeading();
        }
    } else {
        BSObjectTriggerEvent(script, 300, 0, 0, false);
        turnAnglePending = 0;
        flocoHeading = player->field_e2c;
    }
    CVector3 position = transform.GetPos();
    transform.BuildRotZ(flocoHeading);
    transform.Translate(position);
}

static inline float Wrap(float angle) {
    if (!(angle <= 3.14159265f)) {
        angle -= 6.2831853f;
    } else if (!(angle >= -3.14159265f)) {
        angle += 6.2831853f;
    }
    return angle;
}

float CAnimatedPlayer::GetValue(const char *name) {
    if (!strcmp(name, "MoveType")) {
        float rate;
        int count;
        GetFlocoParams(rate, count);
        return count;
    }
    if (!strcasecmp(name, "PostureType")) {
        return player->pathFlags & 0x400000 ? 0.0f : 1.0f;
    }
    if (!strcmp(name, "WeaponType")) {
        int type = 0;
        if (player->GetCurrentWeapon()) {
            type = player->GetCurrentWeapon()->properties->weaponType;
        }
        return type == 1 ? 0.0f : 1.0f;
    }
    if (!strcasecmp(name, "TurnDir")) {
        float angle = Wrap(player->GetHeading());
        float heading = Wrap(flocoHeading);
        return angle > heading ? 0.0f : 1.0f;
    }
    if (!strcasecmp(name, "Pitch")) {
        return MathFunClamp(-player->pitch, -0.785398f, 0.785398f) * 1.27323985f;
    }
    if (!strcasecmp(name, "Yaw")) {
        return MathFunClamp(-player->GetHeading(), -0.785398f, 0.785398f) * 1.27323985f;
    }
    return 0.0f;
}

int CAnimatedPlayer::GetWeaponSlot(CWeapon *weapon) {
    CWeapon **slots = weapons;
    int crc = weapon->crc;
    for (int i = 0; i < 4; i++)
        if ((*slots++)->crc == crc) return i;
    return -1;
}

static inline const CMatrix &View(const CPlayerObject *player) {
    return player->camera.localToWorld;
}

static inline CVector3 Position(const CPlayerObject *p) {
    CVector3 v = View(p).GetPos();
    return v;
}

static inline void Add(CVector3 &v, const CVector3 &a, const CVector3 &b) {
    v.Set(a.x + b.x, a.y + b.y, a.z + b.z);
}

void CAnimatedPlayer::GetAimTarget(CVector3 &out) const {
    CVector3 direction = View(player).GetFront();
    direction *= 10.0f;
    if (g_bInMultiplayerMode && player->pathBits.meleeImmune) {
        CMatrix matrix;
        matrix.BuildRotZ(player->field_e2c);
        CVector3 right = matrix.GetRight();
        matrix.Rotate(right, player->field_e20);
        RotateYaw(matrix, player->field_e1c);
        direction = matrix.GetFront();
        direction *= 10.0f;
    }
    Add(out, Position(player), direction);
}

void CAnimatedPlayer::EnableAimModifier(bool enabled) { aimModifier.SetEnabled(enabled); }

int CAnimatedPlayer::LineAlmostCollided(CBullet *) const {}

void CAnimatedPlayer::UpdateAI(float) {}

CAnimatedPlayer *CAnimatedPlayer::AsAnimatedPlayerObject() { return this; }

const CAnimatedPlayer *CAnimatedPlayer::AsAnimatedPlayerObject() const { return this; }

void CAnimatedPlayer::SetScript(BSObject *value) { script = value; }
