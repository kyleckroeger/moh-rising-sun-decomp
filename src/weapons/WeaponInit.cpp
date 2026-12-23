// AI-assisted partial reconstruction from GR8E69. See docs/Weapons.md.
#include "Weapon.h"
#include "ScriptStartup.h"
#include "ScriptTimers.h"
#include "Toilet.h"
#include "../game-containers/EALAResource.h"

void DebugMsg(const char *, ...);
extern "C" int strcasecmp(const char *, const char *);

class CStaticObjectFactory {
  public:
    static CStaticMesh *GetStaticMesh(int, int);
};

namespace EALA {
namespace Character {
class State : public Resource {
  public:
    static Resource::Pointer<State> Load(const char *);
};
}
}

// Descriptive helper.
static inline void Clear(CVector3 &v) { v.x = v.y = v.z = 0.0f; }

void CWeapon::Init(int id, WeaponProperties_struct *data, ISceneNode *owner, short ammo) {
    CStaticObject::Init();
    if (!data)
        DebugMsg("no properties for weapon with crc: 0x%x \n", id);
    field_30 = 0;
    shootType = (EWeaponShootType)1;
    crc = id;
    field_310 = 0.0f;
    infiniteAmmo = 0;
    field_358 = 4.0f;
    holder = owner;
    properties = data;
    weaponClass = data->weaponType;
    model = data->model;
    field_354 = 0.0f;
    forceProximityUpdate = 0;
    field_27 = 0;
    muzzleFlashStatus = 0;
    field_36c = 1.0f;
    field_24 = 0;
    reserveAmmo = ammo > data->infoValue1 ? data->infoValue1 : ammo;
    DoneReloading();
    Clear(position);
    if (holder) {
        int collision = holder->GetCollisionId();
        switch (collision) {
        case 2:
        case 13:
        case 23:
            if (properties->projectile)
                bulletClass = 4;
            else
                bulletClass = 10;
            break;
        case 1:
            if (properties->projectile)
                bulletClass = 3;
            else
                bulletClass = 9;
            break;
        case 5:
            if (properties->projectile)
                bulletClass = 6;
            else
                bulletClass = 11;
            break;
        case 31:
        case 33:
        case 35:
        case 37:
        case 39:
        case 41:
        case 43:
            bulletClass = collision + 1;
            break;
        default:
            bulletClass = -1;
            break;
        }
    }
    ConfigMuzzleFlash();
    const char *name = 0;
    LevelFileContentsStruct_ *resource = TLT_FindNextResourceByTypeAndVal((TLTResourceID)20, 1, id, 0);
    if (resource)
        name = (const char *)resource->data[2]->value;
    if (name) {
        CreateBSObject(name, &script, 0, 0, 0);
        BSObjectTriggerEvent(script, 41, 0, (BSObject *)owner->GetScriptObject(), true);
        model = CStaticObjectFactory::GetStaticMesh(id, -1);
        if (!strcasecmp(name, "NullWeapon"))
            ((ISceneNode *)this)->SetDrawEnabled(false);
    } else {
        script = 0;
    }
    if (resource) {
        const char *file = (const char *)resource->data[4]->value;
        if (file)
            *(EALA::Resource::Pointer<EALA::Character::State> *)&state = EALA::Character::State::Load(file);
        field_364 = *(float *)resource->data[5]->values;
        field_368 = resource->data[6]->value;
    }
    trigger.field2c = trigger.field30 = 0;
    trigger.field34 = trigger.field38 = 0;
    trigger.script = 0;
    ((IObserver *)trigger.node)->Assign((ISceneNode *)this);
}
