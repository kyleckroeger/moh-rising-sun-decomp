// AI-assisted reconstruction from GR8E69: the multiplayer bot object (movement, aiming, firing, grenades, sight, weapon
// choice, pickups and stuck recovery). Method and class names come from the symbol table; member names are inferred.
// See docs/Behaviors.md, docs/SceneObjects.md, docs/research/bot-weapons.md and docs/research/gameplay-linking.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "AIBot.h"
#include <string.h>
#include "SceneObjects.h"
#include "ScriptTimers.h"
#include "Weapon.h"
#include "MathFun.h"
#include "PlayerObject.h"
#include "ScriptProjectile.h"
#include <stdlib.h>
#include "AIDoodad.h"
#include "CRC.h"
#include "ScriptRuntime.h"
#include "Bullet.h"
#include "GameSettings.h"
#include "Capsule.h"
#include "AIFilterGlobal.h"
#include "ObjCreate.h"
#include "BotArea.h"
#include "AISplinePath.h"
#include "BulletFactory.h"
#include "CLine2.h"
#include "Toilet.h"
#include "WeaponFactory.h"
#include "Volume.h"

extern "C" float sqrtf(float);
extern "C" float atan2f(float, float);
extern "C" float cosf(float);
extern "C" int strcasecmp(const char *, const char *);
extern "C" int printf(const char *, ...);
void DebugMsg(const char *, ...);
void MakeNoise(ISceneNode *, int, float, int);
int MathFunRandomSign();
int IsPointVisible(const CVector3 &, const CVector3 &);
bool ClipLineToBorderEdge(CAreaPathNode *, CVector3 &, CVector3 &, CAreaPathNode **);
bool DirectPath(CAreaPathNode *, CLine2 &);
DumpObject *HitDumpObject(CStaticObject *, PickupInfo *);

extern int g_bTeamDM;
extern int g_NumPlayers;
extern int g_logicalFrameNum;
extern int g_levelWeaponSetID;
extern CLine2 g_BorderLine;
extern float PHYS_RUNSPEED, PHYS_JUMPSPEED, MP_SPEED_SCALE;

int g_bUseWeaponSet = 1;
static int g_bBotsStartWithOneWeapon = 0;
int g_bBotStartWeapon = 3;
static float s_Damage = 0.0f;
static float MMG_FIRE_DELAY = 3.0f;
static float PLAYER_AIM_HEIGHT_ADJUST = -0.4f;
// The aim's sideways error over four seconds, scaled by the bot's skill.
static SGraphPair Aim_Response[21] = {
    {0.0f, 1.0f}, {0.2f, 0.906f}, {0.4f, 0.772f}, {0.6f, 0.48f}, {0.8f, 0.171f}, {1.0f, -0.184f}, {1.2f, -0.394f},
    {1.4f, -0.5f}, {1.6f, -0.353f}, {1.8f, -0.2f}, {2.0f, 0.0f}, {2.2f, 0.119f}, {2.4f, 0.0f}, {2.6f, -0.1f},
    {2.8f, 0.0f}, {3.0f, 0.084f}, {3.2f, 0.0f}, {3.4f, -0.1f}, {3.6f, 0.0f}, {3.8f, 0.072f}, {4.0f, -0.044f}
};
float BOT_RUNSPEED = PHYS_RUNSPEED * MP_SPEED_SCALE;
float BOT_WALKSPEED = BOT_RUNSPEED * 0.5f;
static float BOT_JUMPSPEED = PHYS_JUMPSPEED;

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline void Scale(CVector3 &out, const CVector3 &v, float factor) {
    out.x = v.x * factor;
    out.y = v.y * factor;
    out.z = v.z * factor;
}

static inline void Add(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z + b.z;
}

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline void Cross(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    CVector3 tmp;
    tmp.Set(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
    out.Set(tmp.x, tmp.y, tmp.z);
}

static inline void NormalizeXY(CVector3 &v) {
    v.z = 0.0f;
    float length = sqrtf(v.LengthSquaredXY());
    if (length != 0.0f)
        v *= 1.0f / length;
}

float CBotObject::GetClock() { return g_BotMan.clock; }
CAIObject *CBotObject::GetEnemyAI(unsigned int index) { return g_BotMan.enemies[index]; }
EnemyInfo &CBotObject::GetEnemyInfo(unsigned int index) { return enemyInfo[index]; }
EnemyInfo *CBotObject::GetpEnemyInfo(unsigned int index) { return &enemyInfo[index]; }

int CBotObject::EnemyInView() {
    return enemyInView ? enemyInView->inView != 0 : 0;
}

float CBotObject::GetHealth() { return aiObject->health; }
const char *CBotObject::GetName() { return name; }
unsigned char CBotObject::GetPlayerIndex() { return playerIndex; }
int CBotObject::GetTeam() { return aiObject->team; }
float CBotObject::GetHealthPercent() { return aiObject->health * 100.0f / aiObject->maxHealth; }

void CBotObject::SetLookTarget(const CVector3 &target) {
    lookTargetExpireTime = GetClock() + 1.0f;
    lookAlongPath = 0;
    lookTarget = target;
    if (!(GetClock() <= lookTargetExpireTime))
        lookTargetExpireTime = 0.0f;
}

void CBotObject::SetMoveTarget(const CVector3 &target) { moveTarget = target; }
void CBotObject::LookAlongPath() { lookAlongPath = 1; }
int CBotObject::FollowingAStar() { return aiObject->locomotion.walkType == 2; }
void CBotObject::StopAStar() { aiObject->locomotion.walkType = 0; }

int CBotObject::WithinGrenadeBlastRadius() {
    int within = 0;
    if (!(grenadeDistanceSquared < 0.0f))
        within = grenadeDistanceSquared <= 36.0f;
    return within;
}

void *CBotObject::GetCurrentPathNode() { return aiObject->areaPathFinding.currentNode; }
CampingPoint *CBotObject::GetCurrentCampingPoint() { return &g_BotMan.campingPoints[currentCampingPoint]; }
void CBotObject::SetPlayerIndex(unsigned char index) { playerIndex = index; }
void CBotObject::SetName(const char *newName) { strcpy(name, newName); }

static inline void AddXY(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z;
}

static inline void CrossXY(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    CVector3 tmp;
    tmp.x = 0.0f;
    tmp.y = 0.0f;
    tmp.z = a.x * b.y - a.y * b.x;
    out.x = tmp.x;
    out.y = tmp.y;
    out.z = tmp.z;
}

static inline float WrapYaw(float low, float turn) {
    const float high = 3.14159265f;
    if (!(turn <= high)) {
        do {
            turn -= 6.28318531f;
        } while (turn > high);
    }
    if (!(turn >= low)) {
        do {
            turn += 6.28318531f;
        } while (turn < low);
    }
    return turn;
}

void CBotObject::CalcMove(float dt) {
    static int bSplinePath = 1;
    static float AimHeight = 0.9f;
    static float AimDist = 50.0f;
    static float SpreadAngle = 0.17453294f;
    unsigned int oldMove = moveType;
    CVector3 origin = aiObject->physics.position;
    if (FollowingAStar())
        SetMoveTarget(aiObject->locomotion.GetCurrentObjectivePosition());
    CVector3 destination = moveTarget;
    if (FollowingAStar()) {
        if (bSplinePath)
            spline.GetTargetPos(origin, destination);
        if (lookAlongPath)
            lookTarget = destination;
    }
    CVector3 aim;
    if (lookAlongPath) {
        CVector3 offset;
        offset.x = aiObject->physics.axes.axis1.x * AimDist;
        offset.y = aiObject->physics.axes.axis1.y * AimDist;
        offset.z = 0.0f;
        AddXY(aim, aiObject->physics.position, offset);
    } else {
        aim = lookTarget;
        aim.z += AimHeight;
    }
    aiObject->targeting.SetLastSeenTargetPosition(aim);

    if (!moveState) {
        moveType = 0;
        velocity.y = velocity.x = 0.0f;
    } else {
        CVector3 direction, forward;
        Subtract(direction, destination, origin);
        NormalizeXY(direction);
        int avoid = AvoidGrenade(direction);
        if (avoid && FollowingAStar()) {
            avoidingGrenade = 1;
        } else if (avoidingGrenade && FollowingAStar() && !avoid) {
            avoidingGrenade = 0;
            avoidanceSide = 0;
            if (!DirectPathOK(destination))
                CalcAStarPath(aiObject->locomotion.arbitraryPosition, 0);
        }

        GetForward(forward);
        float dot = forward.x * direction.x + forward.y * direction.y + forward.z * direction.z;
        if (!moveState)
            moveType = 0;
        else if (!(dot >= -0.7071f))
            moveType = 4;
        else if (!(dot >= 0.7071f)) {
            direction.z = 0.0f;
            CrossXY(forward, forward, direction);
            if (forward.z > 0.0f)
                moveType = 3;
            else
                moveType = 2;
        } else
            moveType = 1;
        float speed;
        if (moveState == 2 || aiObject->areaPathFinding.walkPending == 2)
            speed = BOT_RUNSPEED;
        else
            speed = BOT_WALKSPEED;
        direction *= speed;
        velocity.x = direction.x;
        velocity.y = direction.y;
        if (jump) {
            if (onGround) {
                velocity.z += BOT_JUMPSPEED;
                onGround = 0;
                BSObjectTriggerEvent(script, 360, 0, 0, false);
            }
            jump = 0;
        }
    }
    if (moveState == 2)
        MakeNoise(this, 48, 0.0f, 1);

    CVector3 relative;
    Subtract(relative, lookTarget, origin);
    float turn = atan2f(-relative.x, relative.y);
    turn -= yaw;
    const float maxRate = 0.05235988f;
    const float low = -3.14159265f;
    turn = WrapYaw(low, turn);
    goalWalking = __builtin_fabsf(turn) < SpreadAngle;
    turn /= dt;
    if (!(turn <= maxRate))
        turn = maxRate;
    else if (!(turn >= -maxRate))
        turn = -maxRate;
    yawRate = turn;
    GetForward(lookDirection);
    CVector3 speed = velocity;
    speed.z = 0.0f;
    float current = sqrtf(speed.LengthSquaredXY());
    int notify = 0;
    if (!(current > 0.1f)) {
        if (field1ee8 > 0.1f) {
            notify = 1;
            goto done;
        }
        if (current <= 0.1f)
            goto done;
    }
    if (field1ee8 <= 0.1f || (!(current <= 0.1f) && oldMove != moveType))
        notify = 1;
done:
    if (notify)
        BSObjectTriggerEvent(script, 132, 0, 0, false);
    field1ee8 = current;
}

int CBotObject::CanFireWeapon() {
    if (reloadEndTime >= 0.0f || fireDelay >= 0.0f || !weapons[currentWeaponSlot].weapon || fireBlockState == 5)
        return 0;
    return 1;
}

void CBotObject::StartReload() {
    GetCurrentWeapon()->StartReloading();
    reloadEndTime = GetClock() + 10.0f;
    BSObjectTriggerEvent(script, 361, 0, 0, false);
}

void CBotObject::FireAtEnemy() { fireAtEnemy = 1; }
void CBotObject::Jump() { jump = 1; }
void *CBotObject::GetGrenade() { return grenade; }

float CBotObject::GetMinWeaponRange() {
    return weapons[currentWeaponSlot].rangeGraph.GetValue(0.0f);
}

float CBotObject::GetMaxWeaponRange() {
    return weapons[currentWeaponSlot].rangeGraph.GetValue(1.0f);
}

CBotObject::CBotObject() { playerIndex = 0; }
CBotObject::~CBotObject() {}

void CBotObject::BeginUpdate(float dt) {
    static float GRENADE_START_Z = 1.0f;
    CSoldierObject::BeginUpdate(dt);
    if (!(grenadeDelay < 0.0f) && !(GetClock() <= grenadeDelay)) {
        grenadeDelay = -1.0f;
        CWeapon *weapon = (CWeapon *)GetGrenade();
        CVector3 storage = aiObject->physics.position;
        CVector3 &start = storage;
        start.z += GRENADE_START_Z;
        weapon->position = start;
        weapon->Shoot((EWeaponShootType)0, grenadeShootValue, -1.0f);
        grenadePending = 1;
    }
    if (grenadePending) {
        CWeapon *weapon = (CWeapon *)GetGrenade();
        weapon->Update(dt, false);
        weapon->Shoot((EWeaponShootType)1, 0.0f, -1.0f);
        if (!(weapon->field_310 > 0.0f)) {
            weapon->DoneReloading();
            grenadePending = 0;
        }
    }
}

static inline void PostMultiply(CMatrix &m, const CMatrix &other) {
    CMatrix::s_TempMat = m;
    m.Multiply(CMatrix::s_TempMat, other);
}

void CBotObject::AttemptUpdate(float dt) {
    CSoldierObject::AttemptUpdate(dt);
    CMatrix world = JointMatrices()[1];
    PostMultiply(world, transform);
    worldVolume.CAnimatedVolume::TransformedCopy(localVolume, world);
}

void CBotObject::UpdateAI(float dt) {
    static float DAMAGE_DROP_RATE = 1.0f / 60.0f;
    CSoldierObject::UpdateAI(dt);
    if ((botId ^ g_logicalFrameNum) & 1) {
        float step = dt + dt;
        if (!weapons[currentWeaponSlot].weapon) {
            for (int i = 0; i < 4; ++i)
                if (weapons[i].weapon)
                    SetCurrentWeapon(i, 0, false);
        }
        PathUpdate();
        if (!(field1e70 <= 0.0f) && !(GetClock() <= field1e74)) {
            reactionTime += field1e70;
            field1e70 = 0.0f;
            field1e74 = -1.0f;
        }
        if (!(reactionTime <= 0.0f))
            reactionTime -= step * DAMAGE_DROP_RATE;
        UpdateEnemyInfo(step);
        ChooseWeapon();
        GrenadeCheck();
        if (!(fireDelay < 0.0f) && !(GetClock() <= fireDelay))
            fireDelay = -1.0f;
        if (!(reloadEndTime < 0.0f) && !(GetClock() <= reloadEndTime)) {
            reloadEndTime = -1.0f;
            GetCurrentWeapon()->DoneReloading();
        }
        ProcessState();
        UpdateTargetting();
        if (fireAtEnemy && CanFireWeapon())
            ShootEnemy();
        else
            GetCurrentWeapon()->Shoot((EWeaponShootType)1, 0.0f, -1.0f);
        fireAtEnemy = 0;
    }
    if (fireMMG) {
        if (!(mmgTime >= 0.0f))
            mmgTime += dt;
        else if (mmgIndex != -1) {
            FireMMG((CStaticObject *)g_BotMan.GetMMG(mmgIndex)->gun);
            mmgTime -= MMG_FIRE_DELAY;
        }
    }
    fireMMG = 0;
    CalcMove(dt);
    ClearEvents();
}

// Stands in for a function the linker removed. Its constants, -pi, pi, 2 pi and pi / 30 in this order, are proven by the
// original file; that it wraps an angle and limits it to six degrees is guessed from CalcMove, which starts the same way.
float RemovedTurnLimit(float turn) {
    turn = WrapYaw(-3.14159265f, turn);
    if (!(turn <= 0.10471976f))
        turn = 0.10471976f;
    return turn;
}

void CBotObject::ShootEnemy() {
    static float BURST_ON = 1.5f;
    static float BURST_OFF = 3.0f;
    if (!goalWalking || TeammateInLOF(false))
        return;
    CWeapon *weapon = GetCurrentWeapon();
    if (!weapon->loadedAmmo && weapon->reserveAmmo)
        StartReload();
    SetLookTarget(enemyInView->position);
    float now = GetClock();
    if (field1e90 == 0.0f) {
        CWeapon *current = GetCurrentWeapon();
        if (!current->shootType) {
            float duration = BURST_ON * character.burstSkill;
            field1e90 = now + MathFunRandomReal(duration * 0.33f, duration);
        } else {
            float duration = BURST_OFF * (1.0f - character.burstSkill);
            field1e90 = now + MathFunRandomReal(duration * 0.5f, duration) +
                        current->properties->refireRate * (1.0f / 60.0f);
        }
        if (field1e90 == 0.0f)
            goto fire;
    }
    if (!(now < field1e90))
        field1e90 = 0.0f;
fire:
    BotFireCurrentWeapon();
}

void CBotObject::BotFireCurrentWeapon() {
    static float TargetSpeedFactor = 10.0f;
    static float VelFactor = 10.0f;
    static float StationaryAimFactor = 0.25f;
    static float MaxStatAimDist = 25.0f;
    static float MG_AIM_HEIGHT_ADJUST = 1.45f;

    CVector3 aimStorage, start, direction, origin, lead;
    float speed = 5.0f;
    int defaultType = 0;
    CWeapon *weapon = GetCurrentWeapon();
    int type = defaultType;
    WeaponProperties *props = g_pWeaponFactory->GetWeaponPropertiesByCRC(weapon->crc, &type);
    type = weapon->properties->weaponType;
    if (props)
        speed = props->bulletSpeedScale;
    float selfFactor = 1.0f;
    CVector3 target = enemyInView->position;
    GetPosition(origin);
    CVector3 difference;
    Subtract(difference, target, origin);
    float range = sqrtf(difference.LengthSquared());
    lead = enemyInView->displacement;
    lead *= range / speed + 1.0f;

    CVector3 side;
    side = origin;
    side -= enemyInView->position;
    float length = sqrtf(side.LengthSquared());
    if (length != 0.0f)
        side *= 1.0f / length;
    float x = side.x;
    side.x = side.y;
    side.y = -x;
    float targetSpeed = sqrtf(enemyInView->displacement.LengthSquared()) + enemyInView->displacement.z;
    float targetFactor = targetSpeed * TargetSpeedFactor + 1.0f;
    float velocity = sqrtf(aiObject->physics.displacement.LengthSquared());
    if (!(velocity <= 1.0f))
        velocity = 1.0f;
    selfFactor += VelFactor * velocity;
    float now = GetClock();
    if (!(velocity <= 0.01f))
        enemyInView->lastMovedTime = now;
    float stillTime = now - enemyInView->lastMovedTime;
    float settleTime = (character.aimSkill + 1.0f) * 4.0f;
    float stationary = 1.0f;
    if (!(stillTime <= settleTime) && !(range >= MaxStatAimDist))
        stationary = StationaryAimFactor;
    aimOffset *= targetFactor * selfFactor * stationary;
    side *= aimOffset;
    lead += side;
    lead += target;
    CVector3 &aim = aimStorage;
    aim = lead;

    CPlayerObject *player = enemyInView->ai->GetSceneNode()->AsPlayerObject();
    CMatrix emitter;
    GetBulletEmitterMatrix(emitter);
    start = emitter.GetPos();
    if (player && (player->pathFlags & 0x8000)) {
        aim.z += 1.0f - MG_AIM_HEIGHT_ADJUST;
    } else if (type == 6) {
        if (!IsPointVisible(&start, &aimStorage)) {
            if (enemyInView->ai->IsCrouching())
                aim.z += 0.5f;
            else
                aim.z += 1.0f;
        }
    } else {
        if (enemyInView->ai->IsCrouching())
            aim.z += 0.5f;
        else
            aim.z += 1.0f;
        if (player) {
            aim.z += PLAYER_AIM_HEIGHT_ADJUST;
            if (!IsPointVisible(&start, &aim))
                aim.z -= PLAYER_AIM_HEIGHT_ADJUST;
        }
    }
    Subtract(direction, aimStorage, start);
    BotFireWeapon(currentWeaponSlot, start, direction);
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

int CBotObject::BotFireWeapon(int slot, CVector3 &, CVector3 &aim) {
    CSoldierObject *soldier = this;
    if (!soldier->weapons[slot])
        return 0;
    if (emitterActive) {
        CMatrix storage;
        CMatrix &emitter = storage;
        GetBulletEmitterMatrix(emitter);
        CVector3 origin = emitter.GetPos();
        CVector3 forward = emitter.GetFront();
        Normalize(forward);
        CVector3 direction(aim);
        Normalize(direction);
        float amount = 255.0f;
        soldier->weapons[slot]->direction = direction;
        soldier->weapons[slot]->position = origin;
        if (field1e90 == 0.0f) {
            if (!soldier->weapons[slot]->shootType)
                soldier->weapons[slot]->Shoot((EWeaponShootType)1, amount, -1.0f);
            else
                soldier->weapons[slot]->Shoot((EWeaponShootType)0, amount, -1.0f);
        }
        return 1;
    } else {
        CMatrix joint = JointMatrices()[fireJoint];
        CVector3 origin = joint.GetPos();
        TransformPoint(origin, transform);
        CVector3 direction(aim);
        Normalize(direction);
        float amount = 255.0f;
        CVector3 forward;
        GetForward(forward);
        Normalize(forward);
        direction.Constrain(forward, 0.766f);
        soldier->weapons[slot]->direction = direction;
        soldier->weapons[slot]->position = origin;
        soldier->weapons[slot]->Shoot((EWeaponShootType)3, amount, -1.0f);
        return 1;
    }
}

void CBotObject::ThrowGrenade() {
    static float LeadFactor = 10.0f;
    CVector3 target, lead;
    if (enemyInView && enemyInView->inView) {
        Scale(lead, enemyInView->displacement, LeadFactor);
        Add(target, enemyInView->position, lead);
    } else
        target = retreatFrom;
    ThrowGrenade(target);
}

void CBotObject::ThrowGrenade(const CVector3 &target) {
    static float MAX_GRENADE_DISTANCE = 30.0f;
    static float HI_ANGLE_MIN_HEIGHT = 3.0f;
    static float HI_ANGLE_MIN_ELEV = 0.268f;
    static float GRENADE_THROW_DELAY = 0.4f;
    aiObject->targeting.modifiedPosition = target;
    float amount = aiObject->targeting.TestGrenadeShot(0.52359885f);
    if (amount == -1.0f)
        return;
    float distance = aiObject->physics.position.DistanceSquaredXY(target);
    if (distance > MAX_GRENADE_DISTANCE * MAX_GRENADE_DISTANCE || TeammateInLOF(true))
        return;
    highAngleGrenade = 0;
    float height = target.z - aiObject->physics.position.z;
    if (!(height <= HI_ANGLE_MIN_HEIGHT) && !(height / sqrtf(distance) <= HI_ANGLE_MIN_ELEV))
        highAngleGrenade = 1;
    if (fireBlockState == BotStateCombat && enemyInView && !enemyInView->inView)
        amount *= MathFunRandomReal(1.25f, 2.0f);
    else
        amount *= MathFunRandomReal(1.1f, 1.5f);
    if (!(amount <= 255.0f))
        amount = 255.0f;
    CWeapon *weapon = (CWeapon *)GetGrenade();
    if (weapon) {
        CVector3 origin = aiObject->physics.position;
        CVector3 direction;
        Subtract(direction, target, origin);
        weapon->direction = direction;
        weapon->position = origin;
        grenadeDelay = GetClock() + GRENADE_THROW_DELAY;
        grenadeShootValue = amount;
        GetCurrentWeapon()->Shoot((EWeaponShootType)1, 0.0f, -1.0f);
        fireDelay = GetClock() + 1.0f;
        BSObjectTriggerEvent(script, 363, 0, 0, false);
    }
}

int CBotObject::CanThrowGrenade() {
    if (grenadeDelay >= 0.0f || grenadePending)
        return 0;
    CWeapon *weapon = (CWeapon *)GetGrenade();
    if (weapon && weapon->reserveAmmo > 0 && weapon->field_310 <= 0.0f)
        return 1;
    return 0;
}

void CBotObject::StrafeEnemy() {
    static int CrouchChance = 128;
    CVector3 position(aiObject->physics.position);
    float distance = aiObject->areaPathFinding.destination.DistanceSquaredXY(position);
    if (WithinGrenadeBlastRadius())
        SetMoveState((eBotMoveState)2);
    if (distance < 0.25f || !FollowingAStar()) {
        float health = GetHealthPercent();
        if (!(health >= 99.0f)) {
            CVector3 pack;
            float d = g_BotMan.FindClosestHealthPack(this, pack);
            if (!(d <= 0.0f)) {
                float range = (100.0f - health) * 0.25f + 10.0f;
                if (!(d >= range * range) && ::IsPointVisible(pack, enemyInView->position)) {
                    CalcAStarPath(pack, 0);
                    combatMode = 7;
                    SetMoveState((eBotMoveState)2);
                    return;
                }
            }
        }

        float skill = character.field44;
        float minMove = 0.1f;
        float maxMove = skill * 4.0f + 1.0f;
        float pause = 1.0f - skill;
        float minPause = pause * pause * 10.0f;
        float maxPause = skill * 25.0f + 1.0f;
        if (!moveState) {
            if (GetClock() > combatTimer || IsCurrentWeaponReloading() || reactionTime > 0.0f ||
                WithinGrenadeBlastRadius() || forceCoverMove) {
                SetStrafeTarget();
                float delay = MathFunRandomReal(minMove, maxMove);
                combatTimer = GetClock() + delay;
            }
        } else {
            if (!WantToStrafe()) {
                combatMode = 0;
                coverTimers[0] = 0.0f;
                coverTimers[1] = 0.0f;
                coverTimers[2] = 0.0f;
                return;
            }
            if (!(reactionTime > 0.0f) && !(GetClock() <= combatTimer) && !IsCurrentWeaponReloading() &&
                !WithinGrenadeBlastRadius()) {
                SetMoveState((eBotMoveState)0);
                float delay = MathFunRandomReal(minPause, maxPause);
                combatTimer = GetClock() + delay;
                if ((rand() & 255) < CrouchChance)
                    crouching = 1;
            } else {
                SetStrafeTarget();
            }
        }
    }
    if (moveState && onGround) {
        float chance = character.skills[5];
        if (IsCurrentWeaponReloading())
            chance *= 10.0f;
        if (!(MathFunRandomReal(0.0f, 50.0f) >= chance))
            Jump();
    }
}

static inline void Extend(CVector3 &out, const CVector3 &origin, const CVector3 &direction, float distance) {
    Scale(out, direction, distance);
    out += origin;
}

void CBotObject::SetStrafeTarget() {
    static float MinFwd = 1.0f;
    static float MaxFwd = 7.0f;
    static float MinSide = 1.0f;
    static float MaxSide = 8.0f;
    SetMoveState((eBotMoveState)2);
    float range = weapons[currentWeaponSlot].GetIdealRange(&character);
    float error = enemyInView->distance - range;
    CVector3 origin(aiObject->physics.position);
    CVector3 target(enemyInView->position);
    CVector3 forward, right;
    GetForward(forward);
    GetRightward(right);
    CVector3 step;
    float sign = MathFunRandomSign();
    float ahead = MathFunRandomReal(MinFwd, MaxFwd);
    if (!(error >= 0.0f))
        ahead = -ahead;
    float side = MathFunRandomReal(MinSide, MaxSide) * sign;
    for (int i = 0; i < 4; ++i) {
        CVector3 lateral;
        Scale(lateral, right, side);
        Extend(step, lateral, forward, ahead);
        CVector3 end;
        Add(end, origin, step);
        int valid = 1;
        CAreaPathNode *node;
        if (ClipLineToBorderEdge((CAreaPathNode *)GetCurrentPathNode(), origin, end, &node) &&
            AIPathFinding::IsPointOnNetwork(end))
            valid = origin.DistanceSquaredXY(end) >= 1.0f;
        if (valid && !::IsPointVisible(end, target))
            valid = 0;
        if (valid) {
            CalcAStarPath(end, 0);
            break;
        }
        if (i == 0)
            side = -side;
        else if (i == 1)
            side = 0.0f;
        else if (i == 2)
            ahead = -ahead;
        else
            CalcAStarPath(end, 0);
    }
}

static inline CAnimatedVolume *SetVolumeRadius(CAnimatedVolume *v, float radius) {
    v->radius = radius;
    return v;
}

void CBotObject::Init() {
    CSoldierObject::Init();
    CAnimatedVolume *volume = SetVolumeRadius(&localVolume, 1.2f);
    CVector3 center(0.0f, 0.0f, 0.9f);
    volume->center = center;
    volume->unknown_30 = this;
    animatedVolume = volume;
}

void CBotObject::InitAI() {
    aiDoodad.Init(this);
    InitAI2();
    aiObject->areaPathFinding.spline = &spline;
    if (g_bUseWeaponSet)
        AddWeaponSet();
    else {
        AddWeapon(0, GetStringCRC("M1Garand"), 99);
        AddWeapon(1, 0x00ade017, 120);
        AddWeapon(3, 0x72086336, 32);
        AddWeapon(2, GetStringCRC("NpcWpn_type97Grenade"), 20);
    }

    enemyInView = 0;
    for (unsigned int i = 0; i < 4; ++i)
        weapons[i].Init(GetWeapon(i), &character);
    aimResponse.Set(Aim_Response, 21);
    moveState = 0;
    visionIndex = 0;
    grenadePending = 0;
    fireAtEnemy = 0;
    jump = 0;
    botId = 0;
    threatCount = 0;
    fireMMG = 0;
    field1ec0 = -1;
    combatTimer = -1.0f;
    field1c48 = 0.0f;
    fireDelay = -1.0f;
    reloadEndTime = -1.0f;
    grenadeDistanceSquared = -1.0f;
    grenadeDelay = -1.0f;
    aimStart = 0.0f;
    field1e90 = 0.0f;
    field1ee8 = 0.0f;
    mmgTime = 0.0f;
    grenadeShootValue = 0.0f;
    InitStates();
    ClearEvents();
}

struct BotSoundInput {
    CVector3 position;
    int type;
    BSObject *source;
};

static inline bool IsTeammate(CBotObject *bot, CAIObject *ai) {
    int team = bot->GetTeam();
    return ai->team == team;
}

void CBotObject::ClearEvents() {
    eventIndex = eventCount = 0;
}

void CBotObject::HandleEvent(unsigned short event, void *data) {
    switch (event) {
    case 40:
    case 178:
        DebugMsg("BSEVENT_HIT_BY_BULLET - damage = %f\n", ((float *)data)[1]);
        s_Damage = ((float *)data)[1];
        break;
    case 48:
    case 49: {
        BotSoundInput *sound = (BotSoundInput *)data;
        CAIObject *other = 0;
        eventIndex = 1;
        if (sound->source && sound->source->gameObject) {
            ISceneNode *node = sound->source->gameObject->GetSceneNode();
            if (node) {
                other = node->GetAIObject();
                if (other) {
                    if ((g_bTeamDM && IsTeammate(this, other)) || other == aiObject)
                        eventIndex = 0;
                }
            }
        }
        if (!eventCount && eventIndex) {
            const CVector3 &origin = aiObject->physics.position;
            CVector3 &offset = soundOffset;
            offset.x = sound->position.x - origin.x;
            offset.y = sound->position.y - origin.y;
            offset.z = sound->position.z - origin.z;
            if (other && sound->type == 7)
                soundPosition = other->physics.position;
            else
                soundPosition = sound->position;
            soundPosition.z += 1.0f;
            soundTime = GetClock();
        }
        break;
    }
    }
}

void CBotObject::HandleBulletCollision(CBullet *bullet, const CCollision &collision) {
    static float MY_DRATE_FACTOR = 1.0f;
    static float MY_DAMAGE_RATE_MAX = 10.0f;
    static float ENEMY_DRATE_FACTOR = 0.5f;
    static float ENEMY_DAMAGE_RATE_MAX = 4.0f;
    CSoldierObject::HandleBulletCollision(bullet, collision);
    CVector3 origin;
    ISceneNode *source = bullet->GetFiredBy();
    source->GetPosition(origin);
    float damage = sqrtf(s_Damage);
    field1e70 += damage * MY_DRATE_FACTOR;
    if (!(field1e70 <= MY_DAMAGE_RATE_MAX))
        field1e70 = MY_DAMAGE_RATE_MAX;
    if (!(field1e74 > 0.0f)) {
        float delay = (1.0f - character.field44) * 8.0f;
        field1e74 = GetClock() + delay * delay;
    }

    CAIObject *attacker = 0;
    if (source->AsPlayerObject())
        attacker = source->AsPlayerObject()->aiObject;
    else if (source->AsBotObject())
        attacker = source->AsBotObject()->aiObject;
    if (attacker) {
        for (unsigned int i = 0; i < 8; ++i) {
            if (attacker == GetEnemyAI(i)) {
                CVector3 where;
                GetPosition(where);
                EnemyInfo *info = GetpEnemyInfo(i);
                info->ai = attacker;
                info->position = origin;
                info->lastSeenTime = GetClock();
                info->inView = false;
                info->distance = where.Distance(origin);
                info->damage += damage * ENEMY_DRATE_FACTOR;
                if (!(info->damage <= ENEMY_DAMAGE_RATE_MAX))
                    info->damage = ENEMY_DAMAGE_RATE_MAX;
                break;
            }
        }
        if (!g_bTeamDM || GetTeam() != attacker->team) {
            eventCount = 1;
            if (!enemyInView)
                SetLookTarget(origin);
        }
    }
    for (int i = 0; i < g_GameSettings.profile->players[0].unknown_2[0]; ++i) {
        CBotObject *bot = g_BotMan.bots[i];
        if (bot->aiObject == attacker)
            bot->attributesB[0] += 1.0f;
    }
}

IVolume *CBotObject::GetLocalBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return localVolumeType3;
    case 0:
        return localVolumeType0;
    case 1:
        return (IVolume *)&localVolume;
    case 2:
        return (IVolume *)&localVolumeType2;
    case 4:
        return 0;
    }
    return 0;
}

IVolume *CBotObject::GetWorldBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return worldVolumeType3;
    case 0:
        return worldVolumeType0;
    case 1:
        return (IVolume *)&worldVolume;
    case 2:
        return (IVolume *)&worldVolumeType2;
    case 4:
        return 0;
    }
    return 0;
}

float CBotObject::GetValue(const char *key) {
    if (!strcmp(key, "MoveType"))
        return moveType;
    if (!strcasecmp(key, "PostureType")) {
        static float CROUCH_HEIGHT = -0.125f;
        static float STAND_HEIGHT = -0.5f;
        CVolCapsule *volume = (CVolCapsule *)localVolumeType0;
        if (crouching)
            volume->line = CLine3(CVector3(0.0f, 0.0f, CROUCH_HEIGHT),
                                 CVector3(0.0f, 0.0f, 0.5f));
        else
            volume->line = CLine3(CVector3(0.0f, 0.0f, STAND_HEIGHT),
                                 CVector3(0.0f, 0.0f, 0.5f));
        if (!crouching)
            return 1.0f;
        return 0.0f;
    }
    if (!strcmp(key, "WeaponType")) {
        int type = 0;
        if (GetCurrentWeapon())
            type = GetCurrentWeapon()->properties->weaponType;
        return type == 1 ? 0.0f : 1.0f;
    }
    if (!strcasecmp(key, "Pitch"))
        return 0.0f;
    if (!strcasecmp(key, "Yaw"))
        return 0.0f;
    return 0.0f;
}

void BotEvent(BSObject *object, unsigned short event, void *data) {
    ((CBotObject *)object->gameObject->GetSceneNode())->HandleEvent(event, data);
}

void CBotObject::UpdateEnemyInfo(float dt) {
    static int bIgnorePlayers = 0;
    static float NONVIS_PENALTY = 0.0f;
    static float DAMAGE_SCORE_FACTOR = 10.0f;
    CVector3 origin = aiObject->physics.position;
    float best = 10000.0f;
    float now = GetClock();
    previousEnemy = enemyInView;
    EnemyInfo *selected = 0;
    for (unsigned int i = 0; i < 8; ++i) {
        EnemyInfo *info = GetpEnemyInfo(i);
        CAIObject *enemy = GetEnemyAI(i);
        if (!(info->damage <= 0.0f))
            info->damage -= dt * (1.0f / 60.0f);
        if (!enemy || enemy == aiObject)
            continue;
        if (enemy->GetAIStatusVar((aistatus_var)11)) {
            info->damage = 0.0f;
            continue;
        }
        if (g_bTeamDM) {
            int team = GetTeam();
            if (enemy->team == team)
                continue;
        }
        if (bIgnorePlayers) {
            int found = 0;
            for (int j = 0; j < g_NumPlayers; ++j) {
                CPlayerObject *player = g_scene.GetPlayer(j);
                if (player && player->aiObject == enemy) {
                    found = 1;
                    break;
                }
            }
            if (found)
                continue;
        }
        CVector3 position = enemy->physics.position;
        CAIObject *other = (CAIObject *)enemy;
        bool crouching = other->IsCrouching();
        if (IsObjectInBotFieldOfView(position, 80.0f, 0.7853982f, crouching, info->inView)) {
            info->inView = 1;
            info->position = position;
            info->lastSeenTime = now;
            info->displacement = enemy->physics.displacement;
            if (info->displacement.x > 0.01f || info->displacement.y > 0.01f ||
                !(info->displacement.z <= 0.01f))
                info->lastMovedTime = now;
            info->score = info->distance = origin.Distance(enemy->physics.position);
        } else {
            info->inView = 0;
            info->score = 1000.0f;
        }
        if (!(info->damage <= 0.0f)) {
            if (!info->inView)
                info->score = info->distance + NONVIS_PENALTY;
            info->score -= info->damage * DAMAGE_SCORE_FACTOR;
        }
        int bonus = 0;
        if (other->IsPlayer()) {
            CPlayerObject *player = other->GetSceneNode()->AsPlayerObject();
            if (player && (player->pathFlags & 0x8000))
                bonus = 1;
        } else {
            CBotObject *bot = other->GetSceneNode()->AsBotObject();
            if (bot && bot->fireBlockState == 5)
                bonus = 1;
        }
        if (bonus)
            info->score -= info->distance * 0.5f;
        if (info == enemyInView)
            info->score -= 5.0f;
        if (!(info->score >= best) && info->lastSeenTime != -1.0f) {
            best = info->score;
            selected = info;
            enemyInView = selected;
            selected->ai = enemy;
        }
    }
}

void CBotObject::ChooseWeapon() {
    if (CanFireWeapon()) {
        RateWeapons();
        if (bestWeaponIndex != currentWeaponSlot) {
            float current = (&weapons[currentWeaponSlot])->rating;
            float best = (&weapons[bestWeaponIndex])->rating;
            if (current <= 0.0f || !(best - current <= 0.1f))
                ChangeWeapon(bestWeaponIndex);
        }
    }
}

void CBotObject::ChangeWeapon(int index) {
    if (weapons[index].weapon) {
        currentWeaponSlot = index;
        printf("Changed Weapon: -> %s\n", GetCurrentWeapon()->properties->modelName);
        fireDelay = GetClock() + 2.0f;
        if (g_bUseWeaponSet)
            SetCurrentWeapon(index, 0, false);
    }
}

void CBotObject::RateWeapons() {
    float distance;
    if (enemyInView)
        distance = enemyInView->distance;
    else if (fireBlockState == 6)
        distance = GetCurrentCampingPoint()->range;
    else
        distance = 20.0f;
    int best = -1;
    float highest = -1.0f;
    for (unsigned int i = 0; i < 4; ++i) {
        CWeapon *weapon = GetWeapon(i);
        if (weapon && weapon->weaponClass != 7 && weapons[i].weapon) {
            float rating = weapons[i].RateWeapon(weapon, distance);
            if (!(rating <= highest)) {
                highest = rating;
                best = i;
            }
        }
    }
    bestWeaponIndex = best;
}

struct VisionOffset {
    float side, height;
};

static inline bool ClearSight(const CVector3 &eye, const CVector3 &point, CBotObject *owner) {
    return !CAIFilterGlobal::CheckVisionLineToEnvironment(eye, point, owner, 0);
}

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float d = a.x * b.x;
    d += a.y * b.y;
    d += a.z * b.z;
    return d;
}

int CBotObject::IsObjectInBotFieldOfView(const CVector3 &point, float range, float angle,
                                       bool isCrouching, bool wasVisible) {
    CVector3 direction, eye, raised;
    if (!aiObject->IsObjectInVisionDistance(point, range))
        return 0;
    aiObject->GetLookDirection(direction, eye);
    direction = lookDirection;
    if (fireBlockState == 5) {
        const CVector3 &dir = direction;
        CVector3 offset;
        offset.x = dir.x * 2.0f;
        offset.y = dir.y * 2.0f;
        offset.z = dir.z * 2.0f;
        eye += offset;
    }
    raised.Set(point.x, point.y, point.z + 0.8f);
    CVector3 toPoint = raised;
    toPoint -= eye;
    Normalize(toPoint);
    Normalize(direction);
    float dot = Dot(toPoint, direction);
    if (dot < cosf(angle))
        return 0;
    static int bBotVision = 1;
    if (bBotVision) {
        static VisionOffset VisionCycle_Standing[] = {
            {0.0f, 1.2f}, {0.0f, 0.1f}, {0.15f, 0.8f}, {-0.15f, 0.8f}
        };
        static VisionOffset VisionCycle_Crouching[] = {
            {0.0f, 0.8f}, {0.0f, 0.1f}, {0.15f, 0.5f}, {-0.15f, 0.5f}
        };
        CVector3 right;
        CVector3 up(0.0f, 0.0f, 1.0f);
        Cross(right, toPoint, up);
        const VisionOffset &offset = isCrouching ? VisionCycle_Crouching[visionIndex] :
                                                 VisionCycle_Standing[visionIndex];
        for (unsigned int i = 0; i < 4; ++i) {
            raised = point;
            raised.z += offset.height;
            if (offset.side != 0.0f) {
                CVector3 shift;
                shift.Set(right.x * offset.side, right.y * offset.side, right.z * offset.side);
                raised += shift;
            }
            if (!CAIFilterGlobal::CheckVisionLineToEnvironment(eye, raised, this, 0))
                return 1;
            if (++visionIndex > 3)
                visionIndex = 0;
            if (!wasVisible)
                return 0;
        }
    } else {
        float standing[2] = {0.8f, 1.2f};
        float crouched[2] = {0.8f, 0.1f};
        int count = sizeof(standing) / sizeof(standing[0]);
        float *start = isCrouching ? crouched : standing;
        for (int i = 0; i < count; ++i) {
            CVector3 &origin = eye;
            raised = point;
            raised.z += start[i];
            if (ClearSight(origin, raised, this))
                return 1;
        }
    }
    return 0;
}

void CBotObject::SetMoveState(eBotMoveState state) {
    if (state == 2)
        crouching = 0;
    if (moveState != state)
        moveState = state;
}

int CBotObject::AddHealth(int amount) {
    float hp = ((BSGO_Soldier *)aiObject->filter->GetBSGO())->scriptData.hitPoints;
    int benefit = hp < aiObject->maxHealth;
    hp += amount;
    if (!(hp <= aiObject->maxHealth))
        hp = (int)aiObject->maxHealth;
    ((BSGO_Soldier *)aiObject->filter->GetBSGO())->scriptData.hitPoints = hp;
    wantHealth = 0;
    return benefit;
}

void CBotObject::AddAmmo(CWeapon *weapon, int amount) {
    int total = weapon->reserveAmmo + amount;
    if (total > weapon->properties->infoValue1)
        amount = weapon->properties->infoValue1 - weapon->reserveAmmo;
    weapon->AddAmo(amount);
    wantAmmo = 0;
}

static inline float Height(const CVector3 &p) { return p.z; }

void CBotObject::CheckTrigger() {}

int CBotObject::BelowAStarCheck() {
    static float BELOW_ASTAR_TEST_HEIGHT = 1.5f;
    CVector3 position(aiObject->physics.position);
    CAreaPathNode *node = (CAreaPathNode *)GetCurrentPathNode();
    if (!node || !aiObject->areaPathFinding.onNetwork)
        return 0;
    float lowest = 9999999.0f;
    int count = node->linkCount + node->borderVertexCount;
    for (int i = 0; i < count; i++) {
        float z = g_pAreaVertices[node->vertexIndices[i]].z;
        if (!(z >= lowest))
            lowest = z;
    }
    return Height(position) < lowest - BELOW_ASTAR_TEST_HEIGHT;
}

struct RecoveryEvent {
    unsigned int unknown00;
    float damage;
    unsigned char unknown08[24];
};

void CBotObject::PathUpdate() {
    static int BELOW_MESH_RESPAWN = 30;
    static RecoveryEvent Info;
    static unsigned int MAX_STUCK_COUNT = 30;
    static unsigned int RECOVER_STUCK_COUNT = 60;
    static float STUCK_COUNT_JUMP = 8.0f;
    static int JumpTimer = -60;
    static int bStuckRecover = 1;

    if (fireBlockState && --field1f00 <= 0) {
        field1f00 = 15;
        if (BelowAStarCheck()) {
            if (++field1f04 > BELOW_MESH_RESPAWN) {
                DebugMsg("********************************** \n");
                DebugMsg("********************************** \n");
                DebugMsg("********************************** \n");
                DebugMsg("     RESPAWNING STUCK BOT!         \n");
                DebugMsg("********************************** \n");
                DebugMsg("********************************** \n");
                DebugMsg("********************************** \n");
                Info.damage = 100.0f;
                BSObjectTriggerEvent(script, 40, &Info, 0, false);
                field1f04 = 0;
            }
        } else if (--field1f04 < 0) {
            field1f04 = 0;
        }
    }
    if (fireBlockState == BotStateRecover)
        return;
    if (!(++freeFrames <= STUCK_COUNT_JUMP - 1.0f))
        stuckFrames = 0;

    CAILocomotion &locomotion = aiObject->locomotion;
    if (locomotion.walkType == PathWalkTypeAStar && moveState) {
        CVector3 position(aiObject->physics.position);
        CVector3 goal(locomotion.GetCurrentObjectivePosition());
        float distance = position.DistanceXY(goal);
        float change = lastObjectiveDistance - distance;
        if (!(change >= BOT_WALKSPEED * 0.5f) && !(change <= -BOT_RUNSPEED)) {
            if (!(stuckFrames <= STUCK_COUNT_JUMP) && !recoveryCountdown)
                Jump();
            ++stuckFrames;
            freeFrames = 0;
        }
        lastObjectiveDistance = distance;
    } else {
        lastObjectiveDistance = 999999.0f;
    }

    CAIObject *actor = aiObject;
    CAIAreaPathFinding &path = actor->areaPathFinding;
    if (actor->areaPathFinding.walkPending) {
        JumpData *link = path.pendingJump;
        if (actor->areaPathFinding.walkPending == 1) {
            aiObject->locomotion.objectivePosition = link->start;
            if (!(aiObject->physics.position.DistanceSquaredXY(link->start) > 0.25f)) {
                actor->areaPathFinding.walkPending = JumpTimer;
                aiObject->locomotion.objectivePosition = link->point;
                Jump();
            }
        } else if (actor->areaPathFinding.walkPending < 0) {
            if (!(aiObject->physics.position.DistanceSquaredXY(link->point) > 0.25f))
                actor->areaPathFinding.walkPending = 0;
            else if (++actor->areaPathFinding.walkPending == 0)
                ChangeState(BotStateGoto, "Jump failed!");
        }
    }
    if (stuckFrames > MAX_STUCK_COUNT && !freeFrames) {
        DebugMsg("Bot %d is stuck!\n", botId);
        DebugMsg("Last A* from ( %.2f, %.2f, %.2f ) to ( %.2f, %.2f, %.2f )\n",
                 repeatStart.x, repeatStart.y, repeatStart.z, repeatGoal.x, repeatGoal.y, repeatGoal.z);
        if (stuckFrames > RECOVER_STUCK_COUNT)
            ChangeState(BotStateRecover, "Attempting Recovery");
        else if (bStuckRecover) {
            SetMoveState((eBotMoveState)2);
            SetNewObjectivePos();
            fireBlockState = BotStateGoto;
        }
    }
    if (recoveryCountdown)
        --recoveryCountdown;
}

static float GRENADE_BLAST_RADIUS = 49.0f;
static float DIRECT_GRENADE_DIST = 0.5f;

void CBotObject::GrenadeCheck() {
    static float MIN_GRENADE_VELOCITY = 0.05f;
    CVector3 origin, point;
    float nearest = 99999.0f;
    grenadeDistanceSquared = -1.0f;
    GetPosition(origin);
    // This scan follows the +0x1c link, distinct from the factory helper's +0xc0.
    for (CThrownBullet *bullet = g_pBulletFactory->thrown.first; bullet; bullet = (CThrownBullet *)bullet->nextNode) {
        if (bullet->type != 1) {
            if (bullet->type != 2)
                continue;
        }
        ((ISceneNode *)bullet)->GetPosition(point);
        float distance = point.DistanceSquared(origin);
        if (distance >= GRENADE_BLAST_RADIUS || distance >= nearest)
            continue;
        if (!(sqrtf(bullet->velocity.LengthSquared()) >= MIN_GRENADE_VELOCITY)) {
            grenadeDistanceSquared = distance;
            nearest = distance;
            grenadePosition = point;
            stationaryGrenade = 1;
        } else {
            if (bullet->properties->fuseFrames - bullet->field_b0 <= 55.0f - character.field44 * 45.0f)
                continue;
            CVector3 relative, direction, cross, forward;
            GetForward(forward);
            Subtract(relative, origin, point);
            if (forward.x * relative.x + forward.y * relative.y >= 0.0f)
                continue;
            Subtract(relative, origin, point);
            ((ISceneNode *)bullet)->GetForward(direction);
            Cross(cross, relative, direction);
            float length = sqrtf(relative.LengthSquared());
            if (length == 0.0f || sqrtf(cross.LengthSquared()) / length >= DIRECT_GRENADE_DIST)
                continue;
            grenadeDistanceSquared = distance;
            nearest = distance;
            grenadePosition = point;
            stationaryGrenade = 0;
        }
    }
}

int CBotObject::AvoidGrenade(CVector3 &direction) {
    static float MinDist = 1.0f;
    static float repulse = 36.0f;
    float distance = grenadeDistanceSquared;
    if (!(distance < 0.0f)) {
        SetMoveState((eBotMoveState)2);
        CVector3 grenade, origin;
        GetPosition(origin);
        grenade = grenadePosition;
        CVector3 toward;
        Subtract(toward, grenade, origin);
        if (toward.x * direction.x + toward.y * direction.y < 0.0f)
            return 0;
        if (FollowingAStar() && !avoidingGrenade)
            AStarAvoid(direction);
        CVector3 away(-toward.x, -toward.y, -toward.z);
        if (FollowingAStar()) {
            CVector3 next;
            if (aiObject->areaPathFinding.GetNextWalkToPos(next) && DirectPathOK(next))
                aiObject->areaPathFinding.SkipCurrentNode();
            if (avoidanceSide) {
                CVector3 side(-direction.y, direction.x, 0.0f);
                if (avoidanceSide < 0) {
                    side.x = -side.x;
                    side.y = -side.y;
                    side.z = -side.z;
                }
                side *= 2.0f;
                if (!(away.x * side.x + away.y * side.y >= MinDist))
                    direction += side;
            }
        }
        if (!avoidanceSide) {
            if (!(grenadeDistanceSquared >= 9.0f) && stationaryGrenade)
                return 0;
            if (!(grenadeDistanceSquared <= 36.0f)) {
                direction.Zero();
                SetMoveState((eBotMoveState)0);
                return 1;
            }
        }
        Normalize(away);
        away *= repulse;
        CVector3 step;
        step.Set(direction.x * distance, direction.y * distance, direction.z * distance);
        Add(direction, step, away);
        NormalizeXY(direction);
        CVector3 end, delta;
        delta.Set(direction.x * 0.5f, direction.y * 0.5f, direction.z * 0.5f);
        Add(end, origin, delta);
        CAreaPathNode *node;
        if (ClipLineToBorderEdge((CAreaPathNode *)GetCurrentPathNode(), origin, end, &node)) {
            avoidanceSide = 0;
            CVector3 a(g_BorderLine.start.x, g_BorderLine.start.y, 0.0f);
            CVector3 b(g_BorderLine.end.x, g_BorderLine.end.y, 0.0f);
            a -= origin;
            b -= origin;
            if (!(a.x * toward.x + a.y * toward.y > 0.0f)) {
                NormalizeXY(a);
                direction = a;
            } else {
                NormalizeXY(b);
                direction = b;
            }
        }
        return 1;
    }
    return 0;
}

void CBotObject::AStarAvoid(CVector3 &direction) {
    static float AvoidRadius = 5.0f;
    CVector3 grenade, origin;
    GetPosition(origin);
    grenade = grenadePosition;
    CVector3 delta;
    Subtract(delta, grenade, origin);
    CVector3 side(-direction.y, direction.x, 0.0f);
    float length = sqrtf(side.LengthSquared());
    if (length != 0.0f)
        side *= 1.0f / length;

    CVector3 offset;
    offset.Set(side.x * AvoidRadius, side.y * AvoidRadius, side.z * AvoidRadius);
    CVector3 left, right;
    Add(left, grenade, offset);
    Subtract(right, grenade, offset);
    CVector3 unused;
    unused.Zero();
    CAreaPathNode *node = (CAreaPathNode *)GetCurrentPathNode();
    CVector2 a, b;
    a.Set(origin.x, origin.y);
    b.Set(left.x, left.y);
    CLine2 line(a, b);
    bool leftOK = DirectPath(node, line);
    line.end.Set(right.x, right.y);
    bool rightOK = DirectPath(node, line);
    int moveLeft = 1;
    if (!leftOK)
        moveLeft = 0;
    if ((rightOK && !moveLeft) || (!rightOK && moveLeft))
        avoidanceSide = leftOK ? 1 : -1;
}

int CBotObject::DirectPathOK(const CVector3 &target) {
    CVector3 origin;
    GetPosition(origin);
    CVector2 a, b;
    a.Set(origin.x, origin.y);
    b.Set(target.x, target.y);
    CLine2 line(a, b);
    CVector3 offset;
    offset.Zero();
    CAreaPathNode *node = (CAreaPathNode *)GetCurrentPathNode();
    int result;
    if (!node)
        result = 0;
    else
        result = DirectPath(node, line);
    return result;
}

int CBotObject::IsPointVisible(CVector3 *a, CVector3 *b) {
    // GR8E69 flips just the low bit of the collision result.
    return CAIFilterGlobal::CheckVisionLineToEnvironment(*a, *b, this, 0) ^ 1;
}

int CBotObject::CoverPointHasVisibility(const CVector3 &position) {
    CVector3 target(cover.positions[3]);
    CVector3 origin(position);
    CVector3 height;
    CVector3 &up = height;
    up.x = 0.0f;
    up.y = 0.0f;
    up.z = 1.0f;
    target -= cover.positions[2];
    const CVector3 &offset = target;
    target.Set(-target.y, target.x, offset.z);
    target += origin;
    target += height;
    origin += height;
    return IsPointVisible(&origin, &target);
}

void CBotObject::AddWeaponSet() {
    LevelFileContentsStruct_ *set = TLT_FindNextResourceByTypeAndVal((TLTResourceID)13, 0, g_levelWeaponSetID, 0);
    int count = set->data[2]->count;
    for (int i = 0; i < count; ++i) {
        int owned = 0;
        if (set->data[3]->values[i])
            owned = 1;
        int crc = set->data[2]->values[i];
        int ammo = set->data[5]->values[i];
        if (g_bBotsStartWithOneWeapon)
            owned = i == g_bBotStartWeapon;
        if (!owned)
            ammo = 0;
        AddWeapon(i, crc, ammo);
        weapons[i].weapon = owned;
    }
    int crc = set->data[1]->value;
    if (crc) {
        int ammo = set->data[4]->value;
        grenade = g_WeaponFactory.CreateWeaponByCRC(crc, this, ammo);
        DebugMsg("Initializing player grenade CRC 0x%08x, start ammo %d \n", crc, ammo);
    } else
        DebugMsg("Not initializing bot grenade. \n");
}

static inline void ResetAmmo(CWeapon *weapon, int amount) {
    if (amount > weapon->properties->infoValue1)
        amount = weapon->properties->infoValue1;
    weapon->reserveAmmo = amount;
    weapon->loadedAmmo = 0;
    weapon->DoneReloading();
}

void CBotObject::ResetWeaponSet() {
    LevelFileContentsStruct_ *set = TLT_FindNextResourceByTypeAndVal((TLTResourceID)13, 0, g_levelWeaponSetID, 0);
    int count = set->data[2]->count;
    for (int i = 0; i < count; ++i) {
        int ammo = set->data[5]->values[i];
        int owned = 0;
        if (set->data[3]->values[i])
            owned = 1;
        if (g_bBotsStartWithOneWeapon)
            owned = i == g_bBotStartWeapon;
        if (!owned)
            ammo = 0;
        CWeapon *weapon = GetWeapon(i);
        if (weapon)
            ResetAmmo(weapon, ammo);
        weapons[i].weapon = owned;
    }
    CWeapon *weapon = (CWeapon *)GetGrenade();
    if (weapon)
        ResetAmmo(weapon, set->data[4]->value);
}

void CBotObject::OnCollision(const CCollision &collision) {
    ISceneNode *other = (ISceneNode *)(collision.first == this ? collision.second : collision.first);
    if (!fireBlockState && other->GetCollisionId() != 0)
        return;
    if (other->AsBotObject() && !other->AsBotObject()->fireBlockState)
        return;
    if (other->GetCollisionId() == 14) {
        HitPickup((CStaticObject *)other);
        return;
    }

    CAIObject *actor = 0;
    if (other->AsPlayerObject())
        actor = other->AsPlayerObject()->aiObject;
    else if (other->AsBotObject())
        actor = other->AsBotObject()->aiObject;
    if (actor) {
        recoveryCountdown = 3;
        collisionAI = actor;
        if (!g_bTeamDM || !IsTeammate(this, actor)) {
            for (unsigned int i = 0; i < 8; ++i) {
                if (actor == GetEnemyAI(i)) {
                    CVector3 where, origin;
                    GetPosition(where);
                    other->GetPosition(origin);
                    EnemyInfo *info = GetpEnemyInfo(i);
                    info->ai = actor;
                    info->position = origin;
                    info->lastSeenTime = GetClock();
                    info->inView = false;
                    info->distance = where.Distance(origin);
                    if (!(info->damage >= 2.5f))
                        info->damage = 2.5f;
                }
            }
        }
    }
    CSoldierObject::OnCollision(collision);
}

void CBotObject::HitPickup(CStaticObject *object) {
    int take = 0;
    PickupInfo pickup;
    DumpObject *item = HitDumpObject(object, &pickup);
    if (!item)
        return;
    if (pickup.value20 == 2 || pickup.value20 == 3) {
        take = 1;
        CWeapon *weapon = 0;
        for (unsigned int i = 0; i < 4; ++i) {
            CWeapon *candidate = GetWeapon(i);
            if (candidate->crc == pickup.value04)
                weapon = candidate;
        }
        if (weapon) {
            AddAmmo(weapon, pickup.value00);
            if (pickup.value20 == 3) {
                for (int i = 0; i < 4; ++i) {
                    if (GetWeapon(i) == weapon) {
                        weapons[i].weapon = 1;
                        wantWeapon = 0;
                        break;
                    }
                }
            }
        }
    } else if (pickup.value20 == 1)
        take = AddHealth(pickup.value00);
    if (take) {
        if (pickup.script)
            BSObjectTriggerEvent(pickup.script, 116, 0, 0, true);
        MarkDumpObjectForDestruction(item);
    }
}

float g_ftAimOffsetFactor = 10.0f;
float g_ftMinAimDist = 20.0f;

void CBotObject::UpdateTargetting() {
    if (!enemyInView) {
        aimOffset = 0.0f;
        return;
    }
    float now = GetClock();
    float elapsed = 0.0f;
    float period = 4.0f;
    float start;
    float newStart;
    if (enemyInView->inView) {
        start = aimStart;
        if (start != elapsed)
            goto active;
        aimStart = now;
    } else {
        if (aimStart == elapsed)
            return;
        aimStart = elapsed;
    }
    start = aimStart;
    newStart = 0.0f;
    if (start == newStart)
        return;

active:
    elapsed = now - aimStart;
    if (!(elapsed <= period)) {
        newStart = aimStart + period * 0.5f;
        aimStart = newStart;
        elapsed -= period * 0.5f;
    }
    float scale = character.aimSkill;
    if (!(scale >= 0.75f))
        scale = 0.75f;
    float offset = aimResponse.GetValue(elapsed * scale);
    aimOffset = offset * ((1.0f - character.aimSkill) * g_ftAimOffsetFactor);
}

int CBotObject::TeammateInLOF(bool checkTarget) {
    static float MIN_DIST_FROM_LOF = 0.75f;
    float threshold = MIN_DIST_FROM_LOF;
    forceCoverMove = 0;
    if (!g_bTeamDM || !enemyInView)
        return 0;
    int team = GetTeam();
    for (unsigned int i = 0; i < (unsigned int)g_BotMan.enemyCount; ++i) {
        CAIObject *other = g_BotMan.enemies[i];
        if (other == aiObject || other->team != team)
            continue;
        CVector3 origin, teammate, target;
        teammate = other->physics.position;
        GetPosition(origin);
        target = enemyInView->position;
        CVector3 line, offset;
        Subtract(line, target, origin);
        Subtract(offset, teammate, origin);
        if (checkTarget) {
            CVector3 point;
            aiObject->targeting.GetModifiedTargetPosition(point);
            if (teammate.DistanceSquared(point) < 100.0f)
                return 1;
        }
        if (line.x * offset.x + line.y * offset.y <= 0.0f)
            continue;
        CVector3 beyond;
        Subtract(beyond, teammate, target);
        if (beyond.x * line.x + beyond.y * line.y >= 0.0f)
            continue;
        CVector3 cross;
        Cross(cross, offset, line);
        float length = sqrtf(line.LengthSquared());
        if (length != 0.0f && sqrtf(cross.LengthSquared()) / length < threshold) {
            forceCoverMove = 1;
            return 1;
        }
    }
    return 0;
}

