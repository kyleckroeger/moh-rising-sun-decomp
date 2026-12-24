// AI-assisted adaptation of kyleckroeger/moh-frontline-decomp (CC0).
// GR8E69-specific evidence and limitations are in docs/research/player-begin-update.md.

#include "CameraShake.h"
#include "PlayerMatrixInit.h"
#include "Camera.h"
#include "CLine3.h"
#include "Capsule.h"
#include "Fiber.h"
#include "CDBObject.h"
#include "ScriptRuntime.h"
#include "ScriptTimers.h"
#include "TriggerObject.h"
#include "GameSettings.h"
#include "Shell.h"
#include "MathFun.h"
#include "AITargeting.h"

extern "C" double fabs(double);
extern "C" float cosf(float);
extern "C" float acosf(float);
extern "C" float powf(float, float);
float TurnRateToTurnRateMultiplier(float);
float MathFunAtan2F(float, float);
void SlowMOH_Start(float, float, float, float, BSObject *);
void TriggerActivateMessages(BSGO_Basic *, bool);
void DisplayHint();
extern int g_bInMultiplayerMode, g_bCoopMultiplayer;
extern CVector3 CAMERA_CROUCH_OFFSET;
extern float PHYS_TURNSPEED, PHYS_UPDOWN_PERCENT, MMG_TURNSPEED;
extern float PHYS_STRAFESPEED, PHYS_RUNSPEED, PHYS_JUMPSPEED, MP_SPEED_SCALE;
extern float SPIN_THRESHOLD, SPIN_PUSH, ACCUM_PUSH, MIN_ANG_VEL_Z, MAX_ANG_VEL_Z;
extern float STAND_TO_WALK_TRANSITION, WALK_TO_RUN_TRANSITION;

// These two methods precede BeginUpdate in player.cpp and share its literal pool.
// AI-assisted reconstruction from GR8E69; see docs/PlayerObject.md.
#define E(i, j) (a.row[i].x * b.row[0].j + a.row[i].y * b.row[1].j + a.row[i].z * b.row[2].j + a.row[i].w * b.row[3].j)
static inline void Concat(CMatrix &r, const CMatrix &a, const CMatrix &b) {
    r.row[0].x = E(0, x); r.row[0].y = E(0, y); r.row[0].z = E(0, z); r.row[0].w = E(0, w);
    r.row[1].x = E(1, x); r.row[1].y = E(1, y); r.row[1].z = E(1, z); r.row[1].w = E(1, w);
    r.row[2].x = E(2, x); r.row[2].y = E(2, y); r.row[2].z = E(2, z); r.row[2].w = E(2, w);
    r.row[3].x = E(3, x); r.row[3].y = E(3, y); r.row[3].z = E(3, z); r.row[3].w = E(3, w);
}
#undef E
static inline void SetVector(CVector3 &to, const CVector3 &from) { to = from; }
static inline void CopyMatrix(CMatrix &to, const CMatrix &from) { to = from; }
static inline void PreMultiply(CMatrix &m, const CMatrix &o) {
    CMatrix::s_TempMat = m;
    m.Multiply(o, CMatrix::s_TempMat);
}
void CPlayerObject::SetPlayersMountedMGPositions(CMatrix *matrix) {
    localToWorld = *matrix;
    PreMultiply(localToWorld, mountedPlayerOffset);
    CMatrix world;
    CMatrix *w = &world;
    if (!CMatrix::s_ClassInit) CMatrix::InitClass();
    const CMatrix *offset = &mountedOffset;
    Concat(*w, cameraMatrix, localToWorld);
    ((CCamera *)&clip)->CCamera::SetTMLocalToWorld(*w);
    ((CCamera *)&clip)->CCamera::AttemptUpdate(1.0f);
    CMatrix gun;
    CopyMatrix(gun, *matrix);
    if (flags.bit18) {
        if (flags.bit17) offset = &mountedOffsetAlt;
    }
    PreMultiply(gun, *offset);
    SetVector(mountedWeapon->direction, gun.GetFront());
    SetVector(mountedWeapon->position, gun.GetPos());
}

// Adapted from kyleckroeger/moh-frontline-decomp (CC0). See docs/research/frontline-player.md.

static inline void Assign(CVolCapsule &capsule, const CLine3 &line) { capsule.line = line; }

void CPlayerObject::StartPlayerCrouched() {
    pathBits.crouched = 1;
    pathBits.crouching = 0;
    field_270 = 0.0f;
    Assign(*(CVolCapsule *)localVolume, CLine3(CVector3(0.0f, 0.0f, 0.0f), CVector3(0.0f, 0.0f, field_270)));
    ((CVolCapsule *)worldVolume)->CVolCapsule::TransformedCopy(*(IVolume *)localVolume, localToWorld);
}

// Scoped view of the map used by PlayerLightVolumes.cpp. The header lives
// at +4 inside the map. Keep the include profile of the two exact functions.
// The user-written iterator copy constructor is inferred from the dead end() slot.
#include "../../src/stlport/tree.h"
struct PlayerWeaponEntry : _STL::_Rb_tree_node_base {
    int key;
    CPlayerWeaponObject *weapon;
};
struct PlayerWeaponIterator {
    _STL::_Rb_tree_node_base *node;
    PlayerWeaponIterator(_STL::_Rb_tree_node_base *n) : node(n) {}
    PlayerWeaponIterator(const PlayerWeaponIterator &o) : node(o.node) {}
    void operator++() { node = _STL::_Rb_global<bool>::_M_increment(node); }
    PlayerWeaponEntry *operator->() const { return (PlayerWeaponEntry *)node; }
    bool operator!=(const PlayerWeaponIterator &rhs) const { return node != rhs.node; }
};
struct PlayerWeaponMapView {
    int unknown;
    _STL::_Rb_tree_node_base *header;
    PlayerWeaponIterator begin() const { return header->_M_left; }
    PlayerWeaponIterator end() const { return header; }
};

static const float hierarchyRecoil[] __attribute__((section(".rodata.recoil"), aligned(4))) = { 0.02f };
static const char rightHand[] __attribute__((section(".rodata.hand"), aligned(4))) = { 'r', 't', '_', 'h', 'a', 'n', 'd', 0 };

// Every helper below is inferred, including its name and its boundary.
// The matrix helpers take a constant pointer because the original recomputes
// the frame address at each use, as it does for an inlined member's this.
static inline const PlayerWeaponMapView &Weapons(const CPlayerObject &player) {
    return *(const PlayerWeaponMapView *)player.weaponMap;
}

static inline CVolCapsule &Capsule(CPlayerObject &player) { return *(CVolCapsule *)player.localVolume; }

static inline int IsLooking(const CPlayerObject::LookAtTarget &target) { return target.active; }

static inline void SetZ(CVector3 &v, float z) { v.z = z; }

static inline void SetPlanar(CVector3 *const out, const CVector3 &v) {
    out->x = v.x;
    out->y = v.y;
    out->z = 0.0f;
}

static inline void SetScaled(CVector3 &out, const CVector3 &v, float scale) {
    out.x = v.x * scale;
    out.y = v.y * scale;
    out.z = v.z * scale;
}

static inline float &Component(CVector3 &v, int i) { return (&v.x)[i]; }

static inline void SetBinoculars(CPlayerObject &player, bool on) { player.pathBits.binoculars = on; }

static inline void CopyMatrix(CMatrix *const matrix, const CMatrix &other) { *matrix = other; }

static inline void LoadIdentity(CMatrix *const matrix) { matrix->GetSlot(0); }

static inline void MultiplyLeft(CMatrix *const matrix, const CMatrix &left) {
    CMatrix::s_TempMat = *matrix;
    matrix->Multiply(left, CMatrix::s_TempMat);
}

static inline void RotateInPlace(CMatrix *const matrix, const CVector3 &axis, float angle) {
    CMatrix storage;
    CMatrix &rotation = InitMatrix(storage);
    CVector3 position = matrix->GetPos();
    matrix->SetPos(CVector3(0.0f, 0.0f, 0.0f));
    rotation.BuildRot(axis, angle);
    MultiplyLeft(matrix, rotation);
    matrix->SetPos(position);
}

static inline CVector3 EndCopy(const CLine3 &line) { return line.end; }

static inline int Input(const CPlayerObject &player, unsigned short key) {
    return g_inputMgr.GetValue((unsigned char)player.playerIndex, key);
}

static inline int ZoomType(const CPlayerWeaponObject *weapon) {
    return g_cheats.unknown_8 ? 3 : weapon->field_3ac;
}

static inline const SPlayerProfile &Profile(const CPlayerObject &player) {
    SCoreGameSettings *settings = g_GameSettings.profile;
    return settings->profiles[settings->profileIndex[player.playerIndex]];
}


static inline void UnitDirection(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline void UnitDirectionXY(CVector3 &v) {
    float length = sqrtf(v.LengthSquaredXY());
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline void HideWeapon(CPlayerWeaponObject *weapon) {
    weapon->visible = 0;
    weapon->SetDrawDelay(1);
}

static inline float DirectionDot(const CVector3 &a, const CVector3 &b) {
    float result = a.x * b.x + a.y * b.y;
    result += a.z * b.z;
    return result;
}

static inline void RotateYaw(CMatrix *const matrix, float angle) {
    RotateInPlace(matrix, CVector3(0.0f, 0.0f, 1.0f), angle);
}

static inline void TransformVector(CVector3 &out, const CMatrix &m, const CVector3 &v) {
    CVector3 r;
    r.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x;
    r.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y;
    r.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z;
    out = r;
}

static inline float Min(float a, float b) {
    if (!(a <= b))
        a = b;
    return a;
}

static inline float Max(float a, float b) {
    if (!(a >= b))
        a = b;
    return a;
}

static inline float AirSpeed(float speed) { return 0.1f * speed; }

// Inferred local helper. While climbing the default is retained without a probe.
struct PlayerGroundContact {
    bool supported;

    PlayerGroundContact() : supported(false) {}

    void Test(const CPlayerObject &player, int result) {
        if (result == 1) {
            supported = false;
            if (!player.pathBits.peekAllowed)
                return;
        }
        supported = true;
    }
};

void CPlayerObject::BeginUpdate(float dt) {
    CVector3 previous = velocity;
    SetZ(previous, 0.0f);

    float priorSpeed = sqrtf(previous.LengthSquaredXY());
    float turnMultiplier = TurnRateToTurnRateMultiplier(Profile(*this).unknown_24);
    for (PlayerWeaponIterator it = Weapons(*this).begin(); it != Weapons(*this).end(); ++it)
        ((CAnimObject *)it->weapon)->lightVolumes.Update(dt);

    PlayerGroundContact contact;
    float pitchRate = 0.0f;
    float yawRate = 0.0f;

    if (!pathBits.climbing) {
        const float margin = 0.05f;
        IVolume *world = (IVolume *)((ISceneNode *)g_scene.world)->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
        CVector3 start = localToWorld.GetPos();
        CLine3 line(start, CVector3(start.x, start.y, start.z - Capsule(*this).radius - margin));
        CVolFiber fiber(line);
        CCollision collision;
        CCDBObject::DisablePassThru(true);
        int result = world->TestCollision(fiber, collision, false);
        CCDBObject::DisablePassThru(false);
        contact.Test(*this, result);
    }
    bool onGround = contact.supported;

    if (Input(*this, 20)) {
        if (pathBits.meleeImmune)
            field_e20 = 0.0f;
        else if (flags.pitchWhileMounted)
            pitch = 0.0f;
    }
    bool jump = (bool)Input(*this, 10);
    if (g_cheats.unknown_c && jump)
        SlowMOH_Start(0.0f, 450.0f, 60.0f, 0.1f, 0);
    if (!((float)fabs(fovRate) <= 0.0f)) {
        fov = (fovRate * dt) * 0.01668335125f + fov;
        if (!(fovRate <= 0.0f)) {
            if (!(fov < fovTarget)) {
                fovRate = 0.0f;
                fov = fovTarget;
            }
        } else if (!(fov > fovTarget)) {
            fovRate = 0.0f;
            fov = fovTarget;
        }
    }
    if (g_bInMultiplayerMode && fireDelay > 0)
        fireDelay -= (int)dt;
    CWeapon *weapon = GetCurrentWeapon();
    if (weapon && weapon->reloading && weapon->reserveAmmo)
        pathBits.noShells = 0;
    if (pathBits.noShells || pathBits.binoculars) {
        float zoom = Input(*this, 133) * (1.0f / 127.0f);
        float low = 5.0f;
        if (pathBits.meleeImmune && (mountedGun->flags & 0x80000))
            low = MathFunClamp(35.0f / mountedGun->zoomFov, low, 35.0f);
        if (!((float)fabs(zoom) <= 0.0f)) {
            targetFov += (zoom * (dt * 0.01f)) * 59.94f;
            targetFov = MathFunClamp(targetFov, low, 35.0f);
        }
        TransitionFOV(targetFov, 140.0f);
    } else if (weapon && weapon->reloading) {
        TransitionFOV(35.0f, 140.0f);
    } else if (pathBits.bit27) {
        CPlayerWeaponObject *gun = GetCurrentPlayerWeapon();
        if (gun && ZoomType(gun) == 2)
            TransitionFOV(gun->field_384, 140.0f);
        else
            TransitionFOV(35.0f, 140.0f);
    } else if (!fovMode) {
        TransitionFOV(35.0f, 140.0f);
    }

    pathBits.bit26 = pathBits.bit27;
    float aim = Input(*this, 15);
    if (((GetCurrentPlayerWeapon() && ZoomType(GetCurrentPlayerWeapon()) && !flags.wielding) || pathBits.meleeImmune) &&
        (pathBits.peekAllowed || onGround || pathBits.mmgBlocked || pathBits.bit26)) {
        if (pathBits.bit27)
            pathBits.bit27 = aim > 16.0f;
        else
            pathBits.bit27 = aim > 32.0f;
    } else {
        pathBits.bit27 = 0;
    }
    if (!pathBits.bit27) {
        if (pathBits.peeking)
            localToWorld.SetPos(peekBase);
        pathBits.peeking = 0;
    }
    mountedShotSide = 0;
    if (pathBits.bit11 || !flags.pitchWhileMounted)
        pathBits.bit27 = 0;
    if (pathBits.binoculars)
        pathBits.bit27 = 1;
    if (pathBits.bit27) {
        if (!pathBits.bit26) {
            peekBase = localToWorld.GetPos();
            if (pathBits.mmgBlocked)
                ((AimAdjust *)&targetFind)->Enable();
            else
                targetFind.Disable();
        }
    } else {
        targetFind.Disable();
    }
    if (pathBits.crouched && !flags.canCrouch) {
        BeginStand();
    } else {
        bool crouch = (bool)Input(*this, 11);
        if (crouch && flags.pitchWhileMounted && (onGround || pathBits.mmgBlocked)) {
            if (pathBits.crouched)
                BeginStand();
            else
                BeginCrouch();
        }
    }

    int scheme = g_GameSettings.Get_PlayerControllerSetting(playerIndex);
    bool alternate = false;
    bool firstAxis = true;
    if (scheme <= 2) {
        alternate = scheme == 1;
    } else {
        short buttons[14];
        g_GameSettings.GetControllerButtons(playerIndex, scheme - 3, buttons, 14);
        if (buttons[0] == 18) {
            if (buttons[3] != 17)
                alternate = true;
        } else if (buttons[0] == 16) {
            firstAxis = false;
            alternate = false;
            if (buttons[3] != 15)
                alternate = true;
        }
    }
    if (!pathBits.crouching && flags.pitchWhileMounted) {
        if (pathBits.crouched) {
            float peek = 0.0f;
            if (pathBits.bit27) {
                if (g_bInMultiplayerMode) {
                    if (!alternate)
                        peek = -Input(*this, 6) * (1.0f / 127.0f);
                } else if (!alternate) {
                    peek = -Input(*this, 6) * (1.0f / 127.0f);
                }
            }
            if (!(peek >= 0.01f))
                peek = 0.0f;
            PeekUp(peek);
        } else if (flags.canCrouch) {
            float duck = 0.0f;
            if (pathBits.bit27 && onGround && !alternate) {
                if (g_bInMultiplayerMode)
                    duck = Input(*this, 6) * (1.0f / 127.0f);
                else
                    duck = Input(*this, 6) * (1.0f / 127.0f);
            }
            if (!(duck >= 0.01f))
                duck = 0.0f;
            DuckDown(duck);
        }
        if (field_28c > 0.04000000283f)
            field_28c = 0.04000000283f;
        else if (!(field_28c >= -0.04000000283f))
            field_28c = -0.04000000283f;
        field_28c /= dt;
    }
    cameraOffset.z = EndCopy(Capsule(*this).line).z + CAMERA_CROUCH_OFFSET.z;
    if (pathBits.bit27) {
        if (flags.pitchWhileMounted) {
            float sign;
            if (g_bInMultiplayerMode || g_bCoopMultiplayer)
                sign = Profile(*this).unknown_28 ? -1.0f : 1.0f;
            else
                sign = g_inputMgr.padOption ? -1.0f : 1.0f;
            if (alternate) {
                if (firstAxis)
                    pitchRate = sign * Input(*this, 130) * (1.0f / 127.0f) * PHYS_TURNSPEED;
                else
                    pitchRate = sign * Input(*this, 132) * (1.0f / 127.0f) * PHYS_TURNSPEED;
            } else
                pitchRate = sign * Input(*this, 9) * (1.0f / 127.0f) * (PHYS_TURNSPEED * PHYS_UPDOWN_PERCENT);
            yawRate = -Input(*this, 8) * (1.0f / 127.0f) * PHYS_TURNSPEED;
            CPlayerWeaponObject *gun = GetCurrentPlayerWeapon();
            if (gun || pathBits.meleeImmune) {
                float scale = 1.0f;
                if (pathBits.noShells) {
                    float low = 5.0f;
                    float minimum = 0.04f;
                    if (pathBits.meleeImmune && (mountedGun->flags & 0x80000)) {
                        low = MathFunClamp(35.0f / mountedGun->zoomFov, low, 35.0f);
                        minimum = MathFunClamp(0.3f / mountedGun->zoomFov, minimum, 0.3f);
                    } else if (g_bInMultiplayerMode) {
                        minimum = 0.06f;
                    }
                    float range = 35.0f - low;
                    scale = ((fov - 5.0f) / range) * (0.3f - minimum) + minimum;
                } else if (!pathBits.meleeImmune && ZoomType(gun) == 2) {
                    scale = gun->field_388;
                }
                if (flags.superAimMode)
                    scale += scale;
                pitchRate *= scale;
                yawRate *= scale;
            }
        } else {
            yawRate = pitchRate = 0.0f;
        }
        if (!pathBits.bit17) {
            acceleration.x = 0.0f;
            acceleration.y = 0.0f;
            if (!pathBits.mmgBlocked)
                PeekLeftRight();
            else
                peekBase = localToWorld.GetPos();
        } else {
            peekBase = localToWorld.GetPos();
        }
        if (pathBits.peekAllowed || pathBits.peeking) {
            pathBits.bit17 = 0;
            acceleration.z = 0.0f;
        }
        jump = false;
    }
    if (pathBits.bit11) {
        CVector3 target, front;
        ((ISceneNode *)mountedGun)->GetPosition(target);
        CMatrix matrix;
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();
        ((ISceneNode *)mountedGun)->GetTMLocalToWorld(matrix);
        MultiplyLeft(&matrix, mountedPlayerOffset);
        front = matrix.GetFront();
        CVector3 direction;
        direction = localToWorld.GetPos();
        direction.x = target.x - direction.x;
        direction.y = target.y - direction.y;
        direction.z = 0.0f;
        UnitDirectionXY(direction);
        if (!(DirectionDot(direction, front) >= cosf(mmgYawLimit)) &&
            !(mmgYawLimit >= 3.141592741f) && !pathBits.bit12) {
            BSObjectTriggerEvent(script, 170, 0, 0, true);
        } else {
            pathBits.meleeImmune = 1;
            pathBits.bit11 = 0;
            if (currentWeapon) {
                if (g_bInMultiplayerMode) {
                    CSoldierObject *soldier = (CSoldierObject *)body;
                    int slot = soldier->GetAttachPoint(rightHand);
                    soldier->attachSlots[slot].active = 0;
                }
                HideWeapon(currentWeapon);
            }
            field_e20 = field_e1c = 0.0f;
            acceleration.Zero();
            pitch = 0.0f;
            localToWorld = matrix;
            Component(cameraOffset, 0) = 0.0f;
            Component(cameraOffset, 1) = 0.0f;
            Component(cameraOffset, 2) = 0.0f;
            if (g_bInMultiplayerMode) {
                CVector3 heading;
                heading = localToWorld.GetFront();
                UnitDirection(heading);
                field_e2c = MathFunAtan2F(heading.x, heading.y);
            }
        }
    } else if (pathBits.meleeImmune) {
        if (pathBits.bit12) {
            CHierObject *gun = ((ISceneNode *)mountedGun)->AsHierObject();
            CMatrix inherited;
            if (!CMatrix::s_ClassInit)
                CMatrix::InitClass();
            mmgHierarchy->DoBeginUpdate(dt, true);
            CopyMatrix(&inherited, gun->inheritedMatrix);
            CVector3 front = inherited.GetFront();
            if (!flags.mmgRotateWithMech) {
                float oldAngle = MathFunAtan2F(mmgDirection.x, mmgDirection.y);
                field_e1c -= MathFunAtan2F(front.x, front.y) - oldAngle;
            }
            mmgDirection = front;
            if (!(field_e1c <= 3.141592741f))
                field_e1c -= 6.283185482f;
            else if (!(field_e1c >= -3.141592741f))
                field_e1c += 6.283185482f;
        }

        float speed = mountedWeapon == turretWeapon ? PHYS_TURNSPEED : MMG_TURNSPEED;
        float sign;
        if (g_bInMultiplayerMode || g_bCoopMultiplayer)
            sign = Profile(*this).unknown_28 ? -1.0f : 1.0f;
        else
            sign = g_inputMgr.padOption ? -1.0f : 1.0f;
        if (alternate) {
            if (firstAxis)
                pitchRate = mmgTurnScale * (sign * Input(*this, 130) * (1.0f / 127.0f) * (speed * PHYS_UPDOWN_PERCENT));
            else
                pitchRate = mmgTurnScale * (sign * Input(*this, 132) * (1.0f / 127.0f) * (speed * PHYS_UPDOWN_PERCENT));
        } else {
            pitchRate = mmgTurnScale * (sign * Input(*this, 9) * (1.0f / 127.0f) * (speed * PHYS_UPDOWN_PERCENT));
        }
        if (IsLooking(lookAt))
            pitchRate = 0.0f;
        float turn = -Input(*this, 8);
        if (IsLooking(lookAt))
            turn = 0.0f;
        yawRate = mmgTurnScale * turn * (1.0f / 127.0f) * speed;
        if (!((float)fabs(turn) < SPIN_THRESHOLD * turnMultiplier)) {
            ACCUM_PUSH += SPIN_PUSH * dt;
            if (!(turn >= 0.0f))
                yawRate -= ACCUM_PUSH;
            else
                yawRate += ACCUM_PUSH;
        } else {
            ACCUM_PUSH = 0.0f;
        }
        yawRate = MathFunClamp(yawRate, MIN_ANG_VEL_Z * turnMultiplier, MAX_ANG_VEL_Z * turnMultiplier);
        if (mountedWeapon == turretWeapon) {
            if (pitchRate == 0.0f && yawRate == 0.0f) {
                if (flags.flag24) {
                    BSObjectTriggerEvent(script, 23, 0, 0, true);
                    flags.flag24 = 0;
                }
            } else if (!flags.flag24) {
                BSObjectTriggerEvent(script, 22, 0, 0, true);
                flags.flag24 = 1;
            }
        }
        ShakeCamera(field_284, field_288, dt);
        field_e1c += yawRate * dt;
        field_e20 += pitchRate * dt;
        if (!(mmgYawLimit >= 3.141592741f)) {
            field_e1c = Min(mmgYawLimit, field_e1c);
            field_e1c = Max(-mmgYawLimit, field_e1c);
        }
        {
            float limited = mmgPitchLimit;
            if (!(limited <= field_e20))
                limited = field_e20;
            field_e20 = limited;
        }
        {
            float limited = -mmgPitchLimit;
            if (!(limited >= field_e20))
                limited = field_e20;
            field_e20 = limited;
        }

        if (!(field_e1c <= 3.141592741f))
            field_e1c -= 6.283185482f;
        else if (!(field_e1c >= -3.141592741f))
            field_e1c += 6.283185482f;

        CMatrix mount;
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();
        if (!pathBits.bit12) {
            BSObject *object = (BSObject *)((ISceneNode *)mountedGun)->GetScriptObject();
            object->nativeObject->GetRotationMatrix(mount);
            CVector3 position;
            object->nativeObject->GetPosition(position);
            CMatrix view;
            CopyMatrix(&view, localToWorld);
            view.SetPos(position);
            lookAt.UpdatePlayer(view, field_e1c, field_e20, dt);
            float yaw = field_e1c;
            RotateYaw(&mount, field_288 + yaw);

            CMatrix axis;
            CopyMatrix(&axis, mount);
            MultiplyLeft(&axis, mountedPlayerOffset);
            mount.Rotate(axis.GetRight(), -field_e20 - field_284);
            mount.SetPos(position);
            ((IMovingSceneNode *)mountedGun)->SetTMLocalToWorld(mount);
            SetPlayersMountedMGPositions(&mount);
        } else {
            CHierObject *gun = ((ISceneNode *)mountedGun)->AsHierObject();
            LoadIdentity(&mount);
            CVector3 position;
            ((ISceneNode *)gun)->GetPosition(position);
            CMatrix view;
            if (!CMatrix::s_ClassInit)
                CMatrix::InitClass();
            ((ISceneNode *)mountedGun)->GetTMLocalToWorld(view);
            lookAt.UpdatePlayer(view, field_e1c, field_e20, dt);
            float yaw = field_e1c;
            RotateYaw(&mount, field_288 + yaw);

            CMatrix axis;
            CopyMatrix(&axis, mount);
            MultiplyLeft(&axis, mountedPlayerOffset);
            CVector3 right = axis.GetRight();
            if (!flags.mmgFreeDown && !(field_e20 <= 0.0f))
                field_e20 = 0.0f;
            mount.Rotate(right, -field_e20 - field_284);
            CQuaternion rotation;
            rotation.SetFromMatrix(mount);
            gun->SetRotation(rotation);
            gun->DoBeginUpdate(dt, false);
            ((ISceneNode *)mountedGun)->GetTMLocalToWorld(mount);
            SetPlayersMountedMGPositions(&mount);
            if (mmgBase) {
                CMatrix base;
                if (!CMatrix::s_ClassInit)
                    CMatrix::InitClass();
                CHierObject *baseGun = ((ISceneNode *)mmgBase)->AsHierObject();
                LoadIdentity(&base);
                float yaw = field_e1c;
                RotateYaw(&base, field_288 + yaw);
                CQuaternion baseRotation;
                baseRotation.SetFromMatrix(base);
                baseGun->SetRotation(baseRotation);
                baseGun->DoBeginUpdate(dt, false);
            }
        }
        acceleration.Zero();
        cameraOffset.z = cameraOffset.y = cameraOffset.x = 0.0f;
    } else if (!pathBits.bit27) {
        field_e5c = field_e58 = 0.0f;
        if (onGround)
            pathBits.bit17 = 0;
        if (!pathBits.mmgBlocked) {
            float lateral = Input(*this, 7) * (1.0f / 127.0f);
            float forward = -Input(*this, 6) * (1.0f / 127.0f);
            if (pathBits.climbing) {
                if (!g_bInMultiplayerMode)
                    acceleration.x = lateral * PHYS_STRAFESPEED * 0.1f;
                else
                    acceleration.x = lateral * PHYS_STRAFESPEED * MP_SPEED_SCALE * 0.1f;
                acceleration.y *= 0.5f;
                Component(acceleration, 2) = pitch < 0.0f ? forward : -forward;
                Component(acceleration, 2) *= !(acceleration.z <= 0.0f) ? 0.04170837998f : 0.02502502687f;
            } else if (!pathBits.bit17) {
                if (onGround) {
                    if (!g_bInMultiplayerMode)
                        acceleration.x = lateral * PHYS_STRAFESPEED;
                    else
                        acceleration.x = lateral * PHYS_STRAFESPEED * MP_SPEED_SCALE;
                    Component(acceleration, 1) = forward;
                    if (g_bInMultiplayerMode)
                        Component(acceleration, 1) *= PHYS_RUNSPEED * MP_SPEED_SCALE;
                    else
                        Component(acceleration, 1) *= !(forward <= 0.0f) ? PHYS_RUNSPEED : 0.06673340499f;
                    field_10cc = 1.0f;
                } else {
                    if (!g_bInMultiplayerMode) {
                        float airSpeed = AirSpeed(PHYS_STRAFESPEED);
                        Component(acceleration, 0) += lateral * airSpeed;
                        Component(acceleration, 1) += forward * airSpeed;
                    } else {
                        float airSpeed = AirSpeed(PHYS_STRAFESPEED);
                        Component(acceleration, 0) += lateral * airSpeed * MP_SPEED_SCALE;
                        Component(acceleration, 1) += forward * airSpeed * MP_SPEED_SCALE;
                    }
                    float speed2 = acceleration.x * acceleration.x + acceleration.y * acceleration.y;
                    if (!g_bInMultiplayerMode) {
                        if (!(speed2 <= PHYS_RUNSPEED * PHYS_RUNSPEED)) {
                            float scale = PHYS_RUNSPEED / sqrtf(speed2);
                            acceleration.x *= scale;
                            acceleration.y *= scale;
                        }
                    } else if (!(speed2 <= PHYS_RUNSPEED * PHYS_RUNSPEED * MP_SPEED_SCALE * MP_SPEED_SCALE)) {
                        float scale = (PHYS_RUNSPEED * MP_SPEED_SCALE) / sqrtf(speed2);
                        acceleration.x *= scale;
                        acceleration.y *= scale;
                    }
                }
                if (pathBits.peekAllowed)
                    acceleration.z = 0.0f;
                if (pathBits.bit29 && !pathBits.peekAllowed) {
                    if (!(field_10cc <= 0.01f))
                        field_10cc *= powf(0.99f, dt);
                    if (!(field_10cc >= 0.01f))
                        field_10cc = 0.01f;
                    acceleration.x *= field_10cc;
                    acceleration.y *= field_10cc;
                }
            }
        } else {
            acceleration.Zero();
        }
        if (jump && pathBits.climbing)
            pathBits.climbing = 0;
        if (pathBits.crouched && onGround) {
            acceleration.x *= 0.25f;
            acceleration.y *= 0.25f;
        }
        if (flags.pitchWhileMounted) {
            float sign;
            if (g_bInMultiplayerMode || g_bCoopMultiplayer)
                sign = Profile(*this).unknown_28 ? -1.0f : 1.0f;
            else
                sign = g_inputMgr.padOption ? -1.0f : 1.0f;
            pitchRate = sign * Input(*this, 9) * (1.0f / 127.0f) * (PHYS_TURNSPEED * PHYS_UPDOWN_PERCENT);
            float turn = -Input(*this, 8);
            yawRate = turn * (1.0f / 127.0f) * PHYS_TURNSPEED;
            if (!((float)fabs(turn) < SPIN_THRESHOLD * turnMultiplier)) {
                ACCUM_PUSH += SPIN_PUSH * dt;
                if (!(turn >= 0.0f))
                    yawRate -= ACCUM_PUSH;
                else
                    yawRate += ACCUM_PUSH;
            } else {
                ACCUM_PUSH = 0.0f;
            }
            yawRate = MathFunClamp(yawRate, MIN_ANG_VEL_Z * turnMultiplier, MAX_ANG_VEL_Z * turnMultiplier);
        } else {
            yawRate = pitchRate = 0.0f;
        }
    }

    if (!pathBits.mmgBlocked && !pathBits.peekAllowed && !pathBits.bit11 && !pathBits.meleeImmune &&
        !pathBits.climbing && !pathBits.climbCleared && !(acceleration.z > 0.0f)) {
        field_e10 = localToWorld.GetPos().z;
        pathBits.climbCleared = 1;
    }
    float fall = 0.0f;
    if (pathBits.climbCleared && (onGround || pathBits.bit29)) {
        pathBits.climbCleared = 0;
        fall = field_e10 - localToWorld.GetPos().z;
        if (!(fall <= 4.0f)) {
            if (IsInvincible()) {
                ((ISceneNode *)this)->TriggerScriptEvent(225, 0, false);
            } else if (flags.fallingDamage) {
                int damage = (int)((fall - 4.0f) * 5.0f);
                if (damage) {
                    hud.AddHitDirection(1);
                    hud.AddHitDirection(3);
                    hud.AddHitDirection(4);
                    hud.AddHitDirection(2);
                    g_inputMgr.SetFeedback((unsigned char)playerIndex, 11, 0, 3.0f, 0.15f);
                    ((ISceneNode *)this)->TriggerScriptEvent(225, (void *)damage, false);
                }
            }
        }
    }
    if (pathBits.bit18 && !pathBits.mmgBlocked) {
        pathBits.bit18 = 0;
        pathBits.bit17 = 1;
        CVector3 local;
        CMatrix inverse;
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();
        inverse.FastInverse(localToWorld);
        TransformVector(local, inverse, force);
        acceleration += local;
        if (!(acceleration.z >= 0.0f))
            acceleration.z = MathFunClamp(acceleration.z, -0.21f, 0.0f);
        else
            acceleration.z = MathFunClamp(acceleration.z, 0.0f, 0.21f);
    }
    if (onGround && jump && !pathBits.mmgBlocked && !pathBits.crouched && !pathBits.crouching) {
        BSObjectTriggerEvent(script, 360, 0, 0, false);
        acceleration.z += PHYS_JUMPSPEED;
        if (pathBits.bit17) {
            if (!(acceleration.z >= 0.0f))
                acceleration.z = MathFunClamp(acceleration.z, -0.21f, 0.0f);
            else
                acceleration.z = MathFunClamp(acceleration.z, 0.0f, 0.21f);
        }
    } else {
        jump = false;
    }
    if (pathBits.crouching && !pathBits.mmgBlocked && !(field_28c <= 0.0f))
        acceleration.x = acceleration.y = 0.0f;
    if (flags.bit20)
        ((IMovingSceneNode *)this)->Halt();
    TransformVector(velocity, localToWorld, acceleration);
    angularVelocityX = pitchRate;
    angularVelocityZ = yawRate;
    if (field_dc0 > 0.0f || flags.headingOverride) {
        velocity.x = 0.0f;
        velocity.y = 0.0f;
        acceleration.x = 0.0f;
        acceleration.y = 0.0f;
        if (!(field_dc0 <= 0.0f))
            UpdateDeathSequence(dt);
    }
    if ((g_bCoopMultiplayer || g_bInMultiplayerMode) && !(field_d54 <= 0.0f))
        field_d54 -= dt;

    bool secondary = (float)Input(*this, 22) > 0.0f;
    bool fire = (float)Input(*this, 13) > 0.0f;
    if (IsLooking(lookAt))
        fire = false;
    if (!flags.headingOverride) {
        if (!g_scene.GetPlayer(0)->letterbox) {
            if (!flags.hideWeapon) {
                if (currentWeapon || pathBits.meleeImmune) {
                    if (fire) {
                        if (fireDelay <= 0) {
                            BSObjectTriggerEvent(script, 16, 0, 0, true);
                            if (pathBits.meleeImmune && mountedWeapon != turretWeapon) {
                                static float osc = 0.0f;
                                static float osc_add = 1.0f;
                                static float max_osc = 1.0f;
                                static float osc_dist = 0.006f;
                                CMatrix matrix;
                                if (!CMatrix::s_ClassInit)
                                    CMatrix::InitClass();
                                CVector3 offset;
                                if (!pathBits.bit12) {
                                    ((ISceneNode *)mountedGun)->GetTMLocalToWorld(matrix);
                                    SetScaled(offset, matrix.GetFront(), osc_dist * osc);
                                    offset += matrix.GetPos();
                                    matrix.SetPos(offset);
                                    ((IMovingSceneNode *)mountedGun)->SetTMLocalToWorld(matrix);
                                } else {
                                    osc_dist = hierarchyRecoil[0];
                                    SetScaled(offset, mountedPlayerOffset.GetFront(), osc * osc_dist);
                                    offset += mountedPlayerOffset.GetPos();
                                    mountedPlayerOffset.SetPos(offset);
                                }
                                osc += osc_add * dt;
                                if (osc >= max_osc || !(osc > -max_osc)) {
                                    osc = osc_add * max_osc;
                                    osc_add = -osc_add;
                                }
                            }
                        }
                    } else if (flags.flag12) {
                        BSObjectTriggerEvent(script, 149, 0, 0, true);
                        if (pathBits.meleeImmune)
                            mountedWeapon->Shoot((EWeaponShootType)1, 0.0f, -1.0f);
                        else
                            currentWeapon->Shoot((EWeaponShootType)1, 0);
                    } else if (pathBits.meleeImmune) {
                        mountedWeapon->Shoot((EWeaponShootType)1, 0.0f, -1.0f);
                    } else {
                        currentWeapon->Shoot((EWeaponShootType)1, 0);
                    }
                    flags.flag12 = fire;
                }
                if (!pathBits.noShells) {
                    if (Input(*this, 19))
                        BSObjectTriggerEvent(script, 19, 0, 0, false);
                    if (Input(*this, 14))
                        BSObjectTriggerEvent(script, 17, 0, 0, false);
                    if (Input(*this, 18))
                        BSObjectTriggerEvent(script, 18, 0, 0, false);
                    if (secondary)
                        BSObjectTriggerEvent(script, 20, 0, 0, false);
                    else if (flags.flag13)
                        BSObjectTriggerEvent(script, 150, 0, 0, false);
                    flags.flag13 = secondary;
                    if (Input(*this, 12) && flags.triggerChecks)
                        TriggerActivateMessages(script->gameObject.Get(), false);
                }
            } else if (pathBits.binoculars && Input(*this, 12)) {
                if (flags.triggerChecks)
                    TriggerActivateMessages(script->gameObject.Get(), false);
                lookAt.Disable();
                SetBinoculars(*this, false);
                SetHideWeapon(false);
                FreeBinocularOverlay();
            }
        }

        CVector3 planar;
        SetPlanar(&planar, velocity);

        float speed = sqrtf(planar.LengthSquaredXY());
        if (priorSpeed != speed) {
            if (!(speed <= WALK_TO_RUN_TRANSITION)) {
                if (field_112c != 2) {
                    BSObjectTriggerEvent(script, 132, (void *)2, 0, false);
                    field_112c = 2;
                }
            } else if (!(speed <= STAND_TO_WALK_TRANSITION)) {
                if (field_112c != 1) {
                    BSObjectTriggerEvent(script, 132, (void *)1, 0, false);
                    field_112c = 1;
                }
            } else if (field_112c) {
                BSObjectTriggerEvent(script, 132, 0, 0, false);
                field_112c = 0;
            }
        } else if (!(speed > STAND_TO_WALK_TRANSITION) && field_112c) {
            BSObjectTriggerEvent(script, 132, 0, 0, false);
            field_112c = 0;
        }
    }

    if (thrownWeapon) {
        thrownWeapon->Update(dt, false);
        CVector3 forward, origin;
        ((CCamera *)&clip)->CCamera::GetForward(forward);
        ((CCamera *)&clip)->CCamera::GetPosition(origin);
        thrownWeapon->position = origin;
        thrownWeapon->direction = forward;
    }
    if (lookatTrigger) {
        TriggerObject *trigger = lookatTrigger->nativeObject;
        CVector3 target;
        trigger->GetPosition(target);
        CVector3 front;
        {
            CMatrix storage;
            CMatrix &matrix = storage;
            trigger->GetMatrix(InitMatrix(matrix));
            front = storage.GetFront();
        }
        UnitDirection(front);
        front *= lookatValue;
        target += front;

        CVector3 origin;
        ((ISceneNode *)this)->GetPosition(origin);
        CVector3 delta;
        delta.Set(target.x - origin.x, target.y - origin.y, target.z - origin.z);
        UnitDirection(delta);
        CVector3 forward;
        ((ISceneNode *)this)->GetForward(forward);
        UnitDirection(forward);
        if (!(acosf(DirectionDot(forward, delta)) >= lookatAngle))
            BSObjectTriggerEvent(lookatTrigger, 265, 0, (BSObject *)((ISceneNode *)this)->GetScriptObject(), false);
    }

    position = localToWorld.GetPos();
    field_270 = EndCopy(Capsule(*this).line).z;

    ((CAIObjectInterface *)aiObject)->PreUpdate();
    PlaySounds(onGround, jump, fall, dt);
    if (!g_bInMultiplayerMode && !g_bCoopMultiplayer && !g_GameFlow.levelIsShell && Input(*this, 113))
        DisplayHint();
}
