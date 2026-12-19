// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneObjects.h"
#include "Weapon.h"
#include "ScriptRuntime.h"

extern "C" float sqrtf(float);

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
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

int CSoldierObject::FireWeapon(int slot, const CVector3 &, const CVector3 &aim, float amount, bool blind) {
    // The warning checks the current slot. The shot itself goes to the requested slot.
    if (!weapons[currentWeaponSlot]) {
        CVector3 p;
        scriptObject->nativeObject->GetPosition(p);
        DebugMsg("WEAPON WARNING WEAPON WARNING WEAPON WARNING\n");
        DebugMsg("WEAPON WARNING WEAPON WARNING WEAPON WARNING\n");
        DebugMsg("WEAPON WARNING WEAPON WARNING WEAPON WARNING\n");
        DebugMsg("A person is trying to fire a weapon from script although the person's property\n");
        DebugMsg("data says that the person is not supposed to have a weapon!!\n");
        DebugMsg("Persons Class: %s", scriptObject->scriptClass->name);
        DebugMsg("Persons Trigger Location: x: %d, y: %d, z: %d\n", (int)p.x, (int)p.y, (int)GetZ(p));
        return 0;
    }
    if (emitterActive) {
        CMatrix emitter;
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();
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
        CAnimObject *object = (CAnimObject *)this;
        CMatrix joint;
        unsigned int offset = fireJoint * sizeof(CMatrix);
        joint = *(const CMatrix *)(offset + (unsigned int)object->JointMatrices());
        CVector3 origin = joint.GetPos();
        TransformPoint(origin, object->transform);
        CVector3 direction(aim);
        Normalize(direction);
        CVector3 forward;
        ((ISceneNode *)this)->GetForward(forward);
        Normalize(forward);
        direction.Constrain(forward, 0.766f);
        weapons[slot]->direction = direction;
        weapons[slot]->position = origin;
        weapons[slot]->field_24 = blind;
        weapons[slot]->Shoot((EWeaponShootType)3, amount, -1.0f);
        return 1;
    }
}
