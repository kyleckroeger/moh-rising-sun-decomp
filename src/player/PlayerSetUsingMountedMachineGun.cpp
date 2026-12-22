// Adapted from kyleckroeger/moh-frontline-decomp (CC0). See docs/research/frontline-player.md.
#include "PlayerFacing.h"
#include "Camera.h"
#include "MatrixProduct.h"
#include "ScriptRuntime.h"
#include "../../src/triggers/mg_entries.h"
#include "MathFun.h"
#include "BasisRotation.h"
#include "StringCRC.h"

class CWeaponFactory {
  public:
    WeaponProperties *GetWeaponPropertiesByCRC(int, int *);
};
class CBulletFactory {
  public:
    int GetBulletByCRC(unsigned int);
};
extern CWeaponFactory g_WeaponFactory;
extern CBulletFactory g_BulletFactory;
extern int g_bInMultiplayerMode;
extern int g_NumPlayers;
extern CVector3 CAMERA_STAND_OFFSET;
int SearchForClosestMachineGun(ISceneNode *, float);
int BSObjectTriggerEvent(BSObject *, unsigned short, void *, BSObject *, bool);

// Descriptive helper: the constructor missing in CMatrix.h, returning its object.
static inline CMatrix &InitMatrix(CMatrix &matrix) {
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    return matrix;
}

// Shared literals used earlier in player.cpp.
static const char defaultMuzzle[] __attribute__((section(".rodata.muzzle"), aligned(4))) = "Muzzle_puff_MG";
static const char rightHand[] __attribute__((section(".rodata.hand"), aligned(4))) = { 'r', 't', '_', 'h', 'a', 'n', 'd', 0 };

typedef CAttachableObject::AttachMesh GunMesh;

// Descriptive setters; the flag words are written from a bool register.
static inline void SetDisabled(CHierObject &object, bool disabled) {
    object.hierFlags.disabled = disabled;
}

static inline void SetMountedGun(CHierObject &object, bool mounted) {
    object.hierFlags.mountedGun = mounted;
}

void CPlayerObject::SetUsingMountedMachineGun(bool use, CStaticObject *gun) {
    if (use && !pathBits.meleeImmune && !pathBits.bit11) {
        mountedGun = (MountedGunView *)gun;
        pathBits.bit12 = ((ISceneNode *)gun)->AsHierObject() != 0;
        if (pathBits.bit12) {
            CHierObject *hier = ((ISceneNode *)gun)->AsHierObject();
            CStaticObject *sub = 0;
            bool found = false;
            for (int i = 0; i < 20 && !found; ++i) {
                sub = hier->GetSubObject(i);
                if (sub) {
                    GunMesh *mesh = *((CAttachableObject *)sub)->mesh;
                    int count = mesh->nodeCount;
                    GunMesh::Node *node = mesh->nodes;
                    for (int j = 0; j < count; ++j, ++node) {
                        if (node->id == 0x48c00881) {
                            found = true;
                            break;
                        }
                    }
                }
            }
            mmgHierarchy = hier;
            mountedGun = (MountedGunView *)sub;
            TriggerObject *trigger = ((BSObject *)((ISceneNode *)sub)->GetScriptObject())->nativeObject;
            flags.mmgFreeDown = trigger->GetBool("MMGDontRestrictAimDown");
            flags.mmgRotateWithMech = trigger->GetBool("MMGRotatesWithMech");
            SetDisabled(*mmgHierarchy, true);
            SetMountedGun(*(CHierObject *)sub, true);
            CMatrix mountStorage;
            CMatrix &mount = InitMatrix(mountStorage);
            mount = ((CHierObject *)sub)->inheritedMatrix;
            mmgDirection = mount.GetFront();
        } else {
            mmgHierarchy = 0;
            flags.mmgFreeDown = 0;
            flags.mmgRotateWithMech = 0;
        }

        GunMesh **mesh = ((CAttachableObject *)mountedGun)->mesh;
        BSObject *object = (BSObject *)((ISceneNode *)mountedGun)->GetScriptObject();
        TriggerObject *trigger = object->nativeObject;
        mmgPitchLimit = trigger->GetFloat("MaxVerticleAngle") * 0.01745329425f;
        mmgYawLimit = trigger->GetFloat("MaxHorizontalAngle") * 0.01745329425f;
        if (g_bInMultiplayerMode) {
            mmgPitchLimit = MathFunClamp(mmgPitchLimit, 0.0f, 0.7853982449f);
            mmgYawLimit = MathFunClamp(mmgYawLimit, 0.0f, 0.7853982449f);
        }
        flags.flag24 = 0;
        if (trigger->GetBool("Turret")) {
            mountedWeapon = turretWeapon;
            pathBits.bit10 = 1;
            mmgTurnScale = trigger->GetFloat("TurretTurnScale");
        } else {
            pathBits.bit10 = 0;
            mmgTurnScale = 1.0f;
            if (trigger->GetChildType() == (int)0xf6798fe8)
                mountedWeapon = (CWeapon *)field_e90;
            else
                mountedWeapon = (CWeapon *)field_e8c;
        }

        mmgSavedProperties = mountedWeapon->properties;
        mmgSavedRate = mountedWeapon->properties->refireRate;
        mmgSavedBullet = mountedWeapon->properties->bulletIndex;
        int crc = GetStringCRC(trigger->GetString("PlayerUseProperties"));
        int index = 0;
        WeaponProperties *properties = g_WeaponFactory.GetWeaponPropertiesByCRC(crc, &index);
        if (properties)
            mountedWeapon->properties = properties;
        if (object->nativeObject->GetBool("OverrideFirerate"))
            mountedWeapon->properties->refireRate = trigger->GetInt("Firerate");
        if (object->nativeObject->GetBool("OverrideBullets")) {
            int bullet = g_BulletFactory.GetBulletByCRC(GetStringCRC(trigger->GetString("BulletName")));
            if (bullet >= 0)
                mountedWeapon->properties->bulletIndex = bullet;
        }
        int muzzle = object->nativeObject->GetCRC("MuzzleParticle");
        field_fc4 = 1;
        if (!muzzle)
            mmgMuzzleParticle = GetStringCRC(defaultMuzzle);
        float scale = object->nativeObject->GetFloat("MuzzleFlashScale");
        if (!(scale <= 0.0f))
            mmgMuzzleScale.Set(scale, scale, scale);
        else
            mmgMuzzleScale.Set(1.0f, 1.0f, 1.0f);

        pathBits.bit11 = 1;
        int count = (*mesh)->nodeCount;
        GunMesh::Node *node = (*mesh)->nodes;
        flags.bit19 = 0;
        flags.bit18 = 0;
        flags.bit17 = 0;
        bool found = false;
        for (int j = 0; j < count; ++j, ++node) {
            if (node->id == (int)0xe6e804d5) {
                if (!found)
                    mountedOffset = node->matrix;
                else {
                    mountedOffsetAlt = node->matrix;
                    flags.bit18 = 1;
                }
                found = true;
            } else if (node->id == 0x48c00881) {
                mountedPlayerOffset = node->matrix;
                if (g_bInMultiplayerMode && g_NumPlayers == 2)
                    mountedPlayerOffset.Translate(CVector3(0.0f, 0.0f, -0.03f));
            } else if (node->id == 0x11bc0f1f) {
                mmgShellOffset = node->matrix;
                flags.bit19 = 1;
            }
        }

        collisionId = (EClsnId)21;
        if (!pathBits.bit12) {
            mmgSavedId = ((ISceneNode *)mountedGun)->GetCollisionId();
            ((ISceneNode *)mountedGun)->SetCollisionId((EClsnId)22);
            mountedSaved = localToWorld;
        } else {
            CVector3 offset;
            ((ISceneNode *)mmgHierarchy)->GetPosition(offset);
            offset -= localToWorld.GetPos();
            mountedSaved = localToWorld;
            mountedSaved.SetPos(offset);
            mmgSavedId = ((ISceneNode *)mmgHierarchy)->GetCollisionId();
            ((ISceneNode *)mmgHierarchy)->SetCollisionId((EClsnId)22);
        }
        if (field_e88 != (int)mountedGun) {
            mountedWeapon->DoneReloading();
            mountedWeapon->field_310 = 0.0f;
        }
        field_e88 = (int)mountedGun;
        field_1000 = SearchForClosestMachineGun((ISceneNode *)this, 10.0f);
        if (field_1000 >= 0) {
            if (g_pMGTriggerObject[field_1000].positionTrigger == object->nativeObject) {
                if (IsMGUsed(g_pMGTriggerObject[field_1000].sourceTrigger)) {
                    field_1000 = -1;
                    BSObjectTriggerEvent(script, 170, 0, 0, true);
                } else {
                    MarkMGAsUsed(g_pMGTriggerObject[field_1000].sourceTrigger, true);
                }
            } else {
                field_1000 = -1;
            }
        }
    } else if (!use && (pathBits.meleeImmune || pathBits.bit11)) {
        if (field_1000 >= 0) {
            MarkMGAsUsed(g_pMGTriggerObject[field_1000].sourceTrigger, false);
            field_1000 = -1;
        }
        flags.bit19 = 0;
        mountedWeapon->Shoot((EWeaponShootType)1, 0.0f, -1.0f);
        if (currentWeapon) {
            if (g_bInMultiplayerMode) {
                CSoldierObject *soldier = (CSoldierObject *)body;
                int slot = soldier->GetAttachPoint(rightHand);
                soldier->attachSlots[slot].active = 1;
            }
            CPlayerWeaponObject *weapon = currentWeapon;
            weapon->visible = 1;
            weapon->SetDrawDelay(1);
        }

        if (!pathBits.bit12) {
            if (!pathBits.bit11) {
                CVector3 position(0.0f, 0.0f, 0.01f);
                position += mountedSaved.GetPos();
                float roll;
                localToWorld.ToEulerXYZ(pitch, roll, yaw);
                pitch = MathFunClamp(pitch, -1.45f, 1.45f);
                localToWorld.BuildRotZ(yaw);
                localToWorld.SetPos(position);
                CMatrix view;
                if (!CMatrix::s_ClassInit)
                    CMatrix::InitClass();
                cameraOffset = CAMERA_STAND_OFFSET;
                cameraMatrix.BuildTrans(cameraOffset);
                RotatePitch(cameraMatrix, pitch);
                MultiplyRows(view.row, cameraMatrix, localToWorld);
                CCamera &camera = *(CCamera *)&clip;
                camera.CCamera::SetTMLocalToWorld(view);
                camera.CCamera::AttemptUpdate(1.0f);
            }
            ((ISceneNode *)mountedGun)->SetCollisionId(mmgSavedId);
            CMatrix mountStorage;
            CMatrix &mount = InitMatrix(mountStorage);
            ((BSObject *)((ISceneNode *)mountedGun)->GetScriptObject())->nativeObject->GetMatrix(mount);
            ((IMovingSceneNode *)mountedGun)->SetTMLocalToWorld(mount);
        } else {
            if (!pathBits.bit11) {
                CVector3 position;
                ((ISceneNode *)mmgHierarchy)->GetPosition(position);
                position -= mountedSaved.GetPos();
                position += CVector3(0.0f, 0.0f, 0.01f);
                float roll;
                localToWorld.ToEulerXYZ(pitch, roll, yaw);
                pitch = MathFunClamp(pitch, -1.45f, 1.45f);
                localToWorld.BuildRotZ(yaw);
                localToWorld.SetPos(position);
                CMatrix view;
                if (!CMatrix::s_ClassInit)
                    CMatrix::InitClass();
                cameraOffset = CAMERA_STAND_OFFSET;
                cameraMatrix.BuildTrans(cameraOffset);
                RotatePitch(cameraMatrix, pitch);
                MultiplyRows(view.row, cameraMatrix, localToWorld);
                CCamera &camera = *(CCamera *)&clip;
                camera.CCamera::SetTMLocalToWorld(view);
                camera.CCamera::AttemptUpdate(1.0f);
            }
            ((ISceneNode *)mmgHierarchy)->SetCollisionId(mmgSavedId);
            SetDisabled(*mmgHierarchy, false);
            CHierObject *hier = ((ISceneNode *)mountedGun)->AsHierObject();
            SetMountedGun(*hier, false);
            CQuaternion identity;
            identity.Set(0.0f, 0.0f, 0.0f, 1.0f);
            hier->SetRotation(identity);
        }
        mountedWeapon->properties = mmgSavedProperties;
        mountedWeapon->properties->refireRate = mmgSavedRate;
        mountedWeapon->properties->bulletIndex = mmgSavedBullet;
        collisionId = (EClsnId)1;
        pathBits.bit11 = 0;
        pathBits.meleeImmune = 0;
        field_e20 = field_e1c = 0.0f;
        if (mountedWeapon == turretWeapon)
            BSObjectTriggerEvent(script, 23, 0, 0, true);
        mountedWeapon = 0;
    }
}
