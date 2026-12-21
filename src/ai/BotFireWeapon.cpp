// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "Weapon.h"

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

int CBotObject::BotFireWeapon(int slot, CVector3 &, CVector3 &aim) {
    CSoldierObject *soldier = (CSoldierObject *)this;
    if (!soldier->weapons[slot])
        return 0;
    if (soldier->emitterActive) {
        CMatrix storage;
        CMatrix &emitter = storage;
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();
        soldier->GetBulletEmitterMatrix(emitter);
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
        CAnimObject *object = (CAnimObject *)this;
        CMatrix joint;
        unsigned int offset = soldier->fireJoint * sizeof(CMatrix);
        joint = *(const CMatrix *)(offset + (unsigned int)object->JointMatrices());
        CVector3 origin = joint.GetPos();
        TransformPoint(origin, object->transform);
        CVector3 direction(aim);
        Normalize(direction);
        float amount = 255.0f;
        CVector3 forward;
        ((ISceneNode *)this)->GetForward(forward);
        Normalize(forward);
        direction.Constrain(forward, 0.766f);
        soldier->weapons[slot]->direction = direction;
        soldier->weapons[slot]->position = origin;
        soldier->weapons[slot]->Shoot((EWeaponShootType)3, amount, -1.0f);
        return 1;
    }
}
