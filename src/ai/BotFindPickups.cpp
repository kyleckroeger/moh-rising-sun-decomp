// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "ObjCreate.h"
#include "Weapon.h"
extern "C" float sqrtf(float);

static const float healthDistanceLimit[] __attribute__((section(".rodata.limit"), aligned(4))) = {10000000.0f};

struct PickupChoice {
    CVector3 position;
    float distance;
    float alignment;
    int score;
    unsigned char unknown1c[4];
};

// Scoring walks the same array by byte offset, one whole record per iteration.
#define CHOICE_AT(array, offset) \
    (*reinterpret_cast<PickupChoice *>(reinterpret_cast<unsigned char *>(&(array)) + (offset)))

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float d = a.x * b.x;
    d += a.y * b.y;
    d += a.z * b.z;
    return d;
}

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

int CBotObject::FindHealth(CVector3 *where) {
    float best = healthDistanceLimit[0];
    float distance = 0.0f;
    int found = 0;
    CVector3 item, origin;
    PickupChoice choices[50];
    CVector3 enemy, away, delta;
    int count = 0;
    ((ISceneNode *)this)->GetPosition(origin);
    if (enemyInView) {
        enemy = enemyInView->position;
        away = origin;
        away -= enemy;
        Normalize(away);
    }
    for (DumpObject *obj = g_DumpObjectContainer.GetFirstDumpObject(); obj;
         obj = g_DumpObjectContainer.GetNextDumpObject(obj)) {
        if (obj->pickup.value20 == 1) {
            delta = origin;
            ((ISceneNode *)obj->object)->GetPosition(item);
            delta -= item;
            distance = sqrtf(delta.LengthSquared());
            TeamAdjustDistance(distance, item);
            distance -= obj->pickup.value00 * 0.33f;
            if (!enemyInView) {
                if (!(distance >= best)) {
                    best = distance;
                    *where = item;
                    found = 1;
                }
            } else if (count < 50) {
                Normalize(delta);
                (choices + count)->position = item;
                (choices + count)->distance = distance;
                (choices + count)->alignment = Dot(away, delta);
                ++count;
            }
        }
    }
    if (enemyInView && count > 0) {
        for (int i = 0, offset = 0; i < count; ++i, offset += sizeof(PickupChoice)) {
            CHOICE_AT(choices, offset).score = 0;
            if (!(CHOICE_AT(choices, offset).alignment >= 0.0f)) {
                CHOICE_AT(choices, offset).score = 2;
                if (!(CHOICE_AT(choices, offset).alignment <= -0.7071f))
                    CHOICE_AT(choices, offset).score = 3;
            } else
                CHOICE_AT(choices, offset).score = 1;
        }
        PickupChoice *nearest = 0;
        best = healthDistanceLimit[0];
        for (int i = 0; i < count; ++i) {
            if (!((choices + i)->distance >= best)) {
                best = (choices + i)->distance;
                nearest = &choices[i];
            }
        }
        ++nearest->score;
        int high = 0;
        for (int i = 0; i < count; ++i) {
            if ((choices + i)->score > high) {
                high = (choices + i)->score;
                *where = (choices + i)->position;
                found = 1;
            }
        }
    }
    return found;
}

int CBotObject::FindAmmo(CVector3 *where) {
    float best = 10000000.0f;
    float distance = 0.0f;
    int found = 0;
    CVector3 item, origin;
    PickupChoice choices[50];
    CVector3 enemy, away, delta;
    int count = 0;
    ((ISceneNode *)this)->GetPosition(origin);
    if (enemyInView) {
        enemy = enemyInView->position;
        away = origin;
        away -= enemy;
        Normalize(away);
    }
    for (DumpObject *obj = g_DumpObjectContainer.GetFirstDumpObject(); obj;
         obj = g_DumpObjectContainer.GetNextDumpObject(obj)) {
        if ((obj->pickup.value20 == 2 || obj->pickup.value20 == 3) &&
            obj->pickup.value04 == lowAmmoWeaponCRC) {
            delta = origin;
            ((ISceneNode *)obj->object)->GetPosition(item);
            delta -= item;
            distance = sqrtf(delta.LengthSquared());
            TeamAdjustDistance(distance, item);
            if (!enemyInView) {
                if (!(distance >= best)) {
                    best = distance;
                    *where = item;
                    found = 1;
                }
            } else if (count < 50) {
                Normalize(delta);
                (choices + count)->position = item;
                (choices + count)->distance = distance;
                (choices + count)->alignment = Dot(away, delta);
                ++count;
            }
        }
    }
    if (enemyInView && count > 0) {
        for (int i = 0, offset = 0; i < count; ++i, offset += sizeof(PickupChoice)) {
            CHOICE_AT(choices, offset).score = 0;
            if (!(CHOICE_AT(choices, offset).alignment >= 0.0f)) {
                CHOICE_AT(choices, offset).score = 3;
                if (!(CHOICE_AT(choices, offset).alignment <= -0.7071f))
                    CHOICE_AT(choices, offset).score = 4;
            } else
                CHOICE_AT(choices, offset).score = 1;
        }
        PickupChoice *nearest = 0;
        best = 10000000.0f;
        for (int i = 0; i < count; ++i) {
            if (!((choices + i)->distance >= best)) {
                best = (choices + i)->distance;
                nearest = &choices[i];
            }
        }
        ++nearest->score;
        int high = 0;
        for (int i = 0; i < count; ++i) {
            if ((choices + i)->score > high) {
                high = (choices + i)->score;
                *where = (choices + i)->position;
                found = 1;
            }
        }
    }
    return found;
}

int CBotObject::FindWeapon(CVector3 *where, CWeapon *weapon) {
    float best = 10000000.0f;
    float distance = 0.0f;
    int found = 0;
    CVector3 item, origin;
    PickupChoice choices[50];
    CVector3 enemy, away, delta;
    int count = 0;
    ((ISceneNode *)this)->GetPosition(origin);
    if (enemyInView) {
        enemy = enemyInView->position;
        away = origin;
        away -= enemy;
        Normalize(away);
    }
    for (DumpObject *obj = g_DumpObjectContainer.GetFirstDumpObject(); obj;
         obj = g_DumpObjectContainer.GetNextDumpObject(obj)) {
        if (obj->pickup.value20 == 3 &&
            obj->pickup.value04 == weapon->crc) {
            delta = origin;
            ((ISceneNode *)obj->object)->GetPosition(item);
            delta -= item;
            distance = sqrtf(delta.LengthSquared());
            TeamAdjustDistance(distance, item);
            if (!enemyInView) {
                if (!(distance >= best)) {
                    best = distance;
                    *where = item;
                    found = 1;
                }
            } else {
                // Unlike the other two searches, GR8E69 assumes at most 50 matches here.
                Normalize(delta);
                (choices + count)->position = item;
                (choices + count)->distance = distance;
                (choices + count)->alignment = Dot(away, delta);
                ++count;
            }
        }
    }
    if (enemyInView && count > 0) {
        for (int i = 0, offset = 0; i < count; ++i, offset += sizeof(PickupChoice)) {
            CHOICE_AT(choices, offset).score = 0;
            if (!(CHOICE_AT(choices, offset).alignment >= 0.0f)) {
                CHOICE_AT(choices, offset).score = 3;
                if (!(CHOICE_AT(choices, offset).alignment <= -0.7071f))
                    CHOICE_AT(choices, offset).score = 4;
            } else
                CHOICE_AT(choices, offset).score = 1;
        }
        PickupChoice *nearest = 0;
        best = 10000000.0f;
        for (int i = 0; i < count; ++i) {
            if (!((choices + i)->distance >= best)) {
                best = (choices + i)->distance;
                nearest = &choices[i];
            }
        }
        ++nearest->score;
        int high = 0;
        for (int i = 0; i < count; ++i) {
            if ((choices + i)->score > high) {
                high = (choices + i)->score;
                *where = (choices + i)->position;
                found = 1;
            }
        }
    }
    return found;
}

#undef CHOICE_AT
