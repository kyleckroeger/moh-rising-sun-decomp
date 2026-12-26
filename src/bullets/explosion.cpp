// AI-assisted reconstruction from GR8E69; Frontline reference credited in docs/Bullets.md. An explosion visits every node
// in its sphere once, when it is constructed, and sends each one it can reach a hit event.
#include "profile.h"
#include <map>
#include "DwiContainers.h"
#include "Sphere.h"
#include "GameObjects.h"
#include "CRC.h"
#include "Explosion.h"
#include "CameraShake.h"
#include "CLine3.h"
#include "GameSettings.h"
#include "HitByBulletInfo.h"
#include "SceneObjects.h"
#include "ScriptTimers.h"
#include "Shell.h"
#include "WorldObject.h"
extern "C" float sqrtf(float);
extern "C" int rand();
class CAIObject;
void MakeNoise(void *, CAIObject *, const CVector3 &, int, float, bool, int);
void *BSEventGetEventMemoryBlock(unsigned int);
extern int g_bInMultiplayerMode;
extern int g_bCoopMultiplayer;
extern ISceneNode *g_pDirectHitNode;

CExplosion::CExplosion(CScene &scene, const CVector3 &position, float radius,
                      float power, float amount, EScriptBulletType type,
                      ISceneNode *origin, bool checkHeight, bool flag)
    : sphere(radius, position), strength(power), damage(amount), bulletType(type),
      source(origin), heightCheck(checkHeight), field_44(flag) {
    MakeNoise(0, 0, position, 2, power * 6.0f, true, 5);
    scene.VisitAllNodesInVolume(*this, sphere, (ISceneNode::EVolumeType)0, true);
    if (scene.world)
        scene.world->HandleExplosion(*this);
}

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float sum = a.x * b.x + a.y * b.y;
    sum += a.z * b.z;
    return sum;
}
static inline float Length(const CVector3 &v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }

CExplosion::~CExplosion() {}

bool CExplosion::Visit(ISceneNode &node) {
    if (node.GetScriptObject()) {
        if (CheckForObstructions(node) || node.AsAnimatedPlayerObject() || node.AsPlayerWeaponObject()) return false;
        float range = 0.8f * sphere.GetRadius();
        BS_STRUCT_HitByBulletInfo_struct *info = (BS_STRUCT_HitByBulletInfo_struct *)BSEventGetEventMemoryBlock(32);
        float falloff;
        CVector3 delta;
        CVector3 forward;
        node.GetForward(forward);
        node.GetPosition(delta);
        delta -= sphere.GetCenter();
        if (!(Length(delta) <= 1.0f)) {
            float length = Length(delta);
            falloff = 1.0f - (length - 1.0f) / sphere.GetRadius();
        }
        else falloff = 1.0f;
        if (!(falloff >= 0.5f)) falloff = 0.5f;
        if (g_bInMultiplayerMode && g_pDirectHitNode == &node) {
            falloff = 1.0f;
            g_pDirectHitNode = 0;
        }
        info->damage = damage * falloff;
        info->bulletType = bulletType;
        if (source) info->source = (BSObject *)source->GetScriptObject();
        else info->source = 0;
        float facing = Dot(forward, delta);
        if (!(facing > 0.0f)) info->direction = 0;
        else info->direction = 1;
        if (node.AsPlayerObject()) {
            if (node.AsPlayerObject()->IsInvincible()) info->damage = 0.0f;
            else if (g_cheats.oneHitKills) info->damage = 1000.0f;
            if (g_bInMultiplayerMode || g_bCoopMultiplayer) {
                if (!(node.AsPlayerObject()->field_d54 <= 0.0f)) info->damage = 0.0f;
            }
            if (g_bInMultiplayerMode && info->source) {
                if (info->direction == 1) info->location = 10;
                else info->location = 9;
                node.AsPlayerObject()->SetMPShotLocation(info);
            }
        }
        if (node.AsMovingNode() && !(Length(delta) >= range)) {
            CPlayerObject *unused = node.AsPlayerObject();
            if (!BSObjectTriggerEvent((BSObject *)node.GetScriptObject(), 178, info, 0, false)) {
                BS_STRUCT_HitByBulletInfo_struct *copy = (BS_STRUCT_HitByBulletInfo_struct *)BSEventGetEventMemoryBlock(32);
                if (copy) {
                    *copy = *info;
                    if (!g_bInMultiplayerMode) copy->bulletType = 5;
                    if (info->direction == 1) copy->location = 10;
                    else copy->location = 9;
                    BSObjectTriggerEvent((BSObject *)node.GetScriptObject(), 40, copy, 0, false);
                }
            }
        } else if (node.AsHierObject()) {
            info->location = 0;
            BSObjectTriggerEvent((BSObject *)node.GetScriptObject(), 178, info, 0, false);
        } else if (node.AsCollisionVolume()) {
            BSObjectTriggerEvent((BSObject *)node.GetScriptObject(), 40, info, 0, false);
        } else {
            if (!g_bInMultiplayerMode) info->bulletType = 5;
            info->location = rand() % 21;
            BSObjectTriggerEvent((BSObject *)node.GetScriptObject(), 40, info, 0, false);
        }
        CPlayerObject *player = node.AsPlayerObject();
        if (player) {
            IMovingSceneNode *moving = (IMovingSceneNode *)player;
            CVector3 playerForward, playerRight;
            moving->GetForward(playerForward);
            moving->GetRightward(playerRight);
            float ahead = Dot(playerForward, delta);
            float side = Dot(playerRight, delta);
            if (!(side >= -0.7071f)) player->hud.AddHitDirection(2);
            else if (!(side <= 0.7071f)) player->hud.AddHitDirection(4);
            else if (!(ahead >= 0.0f)) player->hud.AddHitDirection(1);
            else player->hud.AddHitDirection(3);
            g_inputMgr.SetFeedback(moving->GetPlayerIndex(), 2, 0, falloff, 1.0f);
            player->SetCameraShake(falloff, 0.0f, 1.0f, 10.0f);
        }
    } else {
        CBullet *bullet = node.AsBullet();
        if (bullet) {
            CThrownBullet *thrown = bullet->AsThrown();
            if (thrown) {
                if (CheckForObstructions(node)) return false;
                thrown->Explode();
            }
        }
    }
    return false;
}

// Descriptive helper; the temporary form is a reconstruction choice.
static inline void TransformPoint(CVector3 &out, const CMatrix &m, const CVector3 &p) {
    CVector3 r;
    r.x = p.x * m.row[0].x + p.y * m.row[1].x + p.z * m.row[2].x + m.row[3].x;
    r.y = p.x * m.row[0].y + p.y * m.row[1].y + p.z * m.row[2].y + m.row[3].y;
    r.z = p.x * m.row[0].z + p.y * m.row[1].z + p.z * m.row[2].z + m.row[3].z;
    out = r;
}

bool CExplosion::TestRay(const CVector3 &position, const CVector3 &startOffset,
                         const CVector3 &endOffset, const CMatrix &matrix) {
    CVector3 center = sphere.GetCenter();
    CVector3 end, start;
    TransformPoint(end, matrix, endOffset);
    TransformPoint(start, matrix, startOffset);
    end += position;
    start += center;
    CLine3 line(start, end);
    CCollision collision;
    collision.lineTest = 0;
    const IVolume *volume = (const IVolume *)((ISceneNode *)g_scene.world)->GetWorldBoundingVolume(
        (ISceneNode::EVolumeType)0);
    return volume->TestCollision(line, collision, false) != 1;
}

// Descriptive helper; the product is built in a temporary and copied by component.
static inline void SetCross(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    CVector3 r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    out.x = r.x;
    out.y = r.y;
    out.z = r.z;
}

bool CExplosion::CheckForObstructions(ISceneNode &node) {
    CVector3 center = sphere.GetCenter();
    CVector3 direction, position;
    node.GetPosition(position);
    direction.x = position.x - center.x;
    direction.y = position.y - center.y;
    direction.z = 0.0f;
    float length = sqrtf(direction.LengthSquaredXY());
    if (length != 0.0f)
        direction *= 1.0f / length;
    if (length < 0.001f)
        return false;

    CVector3 right, up;
    SetCross(right, direction, CVector3(0.0f, 0.0f, 1.0f));
    CMatrix matrix;
    matrix.SetPos(CVector3(0.0f, 0.0f, 0.0f));
    matrix.SetRight(right);
    matrix.SetFront(direction);
    SetCross(up, right, direction);
    matrix.SetUp(up);

    CVector3 start, end;
    float width = 0.25f, height = 1.6f, scale = 1.0f;
    const float half = 0.5f, low = 0.01f;
    if (node.AsPlayerObject()) {
        if (node.AsPlayerObject()->IsPlayerCrouching())
            scale = 0.33f;
        // Only this float at player +0x18c is established, not the volume type.
        position.z -= *(float *)(node.AsPlayerObject()->localVolume + 12);
    } else if (node.AsSoldierObject()) {
        CMatrix look;
        CVector3 head;
        node.AsSoldierObject()->GetLookMatrix(look);
        head = look.GetPos();
        float offset = head.z - position.z;
        if (!(offset >= 0.0f))
            offset = 0.0f;
        scale = offset / height;
    }

    int sign = ShouldHeightCheckBeFlipped(node) ? -1 : 1;
    float reach = height * scale;
    start.Set(0.0f, 0.0f, reach * sign);
    end.Set(width, 0.0f, reach);
    if (!TestRay(position, start, end, matrix))
        return false;
    start.Set(0.0f, 0.0f, reach * (sign * half));
    end.Set(-width, 0.0f, reach * half);
    if (!TestRay(position, start, end, matrix))
        return false;
    start.Set(0.0f, 0.0f, reach * (sign * low));
    end.Set(0.0f, 0.0f, reach * low);
    if (TestRay(position, start, end, matrix))
        return true;
    return false;
}

// Descriptive raw-component view; preserves the original vector-copy lifetimes.
static inline float Z(const CVector3 &v) {
    return *reinterpret_cast<const float *>(reinterpret_cast<const char *>(&v) + 8);
}

bool CExplosion::ShouldHeightCheckBeFlipped(ISceneNode &node) {
    switch (bulletType) {
    case 21:
    case 22:
    case 23: {
        CVector3 position, center;
        node.GetPosition(position);
        center = sphere.GetCenter();
        if (Z(center) - Z(position) > 2.0f)
            return true;
        break;
    }
    default:
        return false;
    }
    return false;
}
