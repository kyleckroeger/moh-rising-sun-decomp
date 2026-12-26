// AI-assisted reconstruction from GR8E69; see docs/SceneObjects.md. The small functions of CSoldierObject that are not
// virtual, in the order their code has in Soldier_object.cpp, whose literals show that they were inlines in a header.
// They are apart from the class because they need CWeapon, whose header includes the scene's classes.
#ifndef GAME_SOLDIER_INLINES_H
#define GAME_SOLDIER_INLINES_H
#include "SoldierObject.h"
#include "Weapon.h"
#include <stdlib.h>

inline void CSoldierObject::SetUpperTranslation(const CVector3 &translation) { upperTranslation = translation; }

inline void CSoldierObject::SetUpperXAngleDifference(float a, float b) {
    upperXAngleMin = a;
    upperXAngleMax = b;
}

inline void CSoldierObject::SetUpperZAngleDifference(float a, float b) {
    upperZAngleMin = a;
    upperZAngleMax = b;
}

inline bool CSoldierObject::IsCurrentWeaponReloading() const {
    CWeapon *weapon = weapons[currentWeaponSlot];
    bool reloading = false;
    if (weapon)
        reloading = weapon->reloading;
    return reloading;
}

inline int CSoldierObject::GetCurrentWeaponType() const {
    CWeapon *weapon = GetCurrentWeapon();
    if (!weapon)
        return -1;
    return weapon->weaponClass;
}

inline CWeapon *CSoldierObject::GetCurrentWeapon() const { return weapons[currentWeaponSlot]; }

inline CWeapon *CSoldierObject::GetWeapon(int slot) const { return weapons[slot]; }

// Stand-ins for inlines that nothing called, so the linker removed them. Proven: 1, 1, 1, 1, 1, 0, -1, 0, -1, 1, 1 in
// Soldier_object.cpp's pool between the constants of SetUpperTranslation and SetMood, and a 1 after SetBlink's, which no
// surviving code reads. A function has each value once, so there were at least seven and one; a copied vector leaves a 1.
// Guessed: everything else, also their place among the inlines that have no constants.
inline float CSoldierObject::RemovedFunction1() const { return 1.0f; }
inline float CSoldierObject::RemovedFunction2() const { return 1.0f; }
inline float CSoldierObject::RemovedFunction3() const { return 1.0f; }
inline float CSoldierObject::RemovedFunction4() const { return 1.0f; }
inline float CSoldierObject::RemovedFunction5(float value) const {
    if (value == 1.0f)
        return 0.0f;
    return -1.0f;
}
inline float CSoldierObject::RemovedFunction6(float value) const {
    if (value == 0.0f)
        return -1.0f;
    return 1.0f;
}
inline float CSoldierObject::RemovedFunction7() const { return 1.0f; }

inline void CSoldierObject::SetMood(EMoodType mood) {
    int chance;
    switch (mood) {
    case 6:
        SetExpression((EExpressionType)8, 1.0f);
        jaw.SetMotionType((EJawType)7);
        SetBlink(3);
        break;
    case 0:
        SetExpression((EExpressionType)4, 1.0f);
        chance = rand() % 100;
        if (chance < 50)
            jaw.SetMotionType((EJawType)5);
        else
            jaw.SetMotionType((EJawType)6);
        SetBlink(1);
        break;
    case 1:
        chance = rand() % 100;
        if (chance < 50) {
            SetExpression((EExpressionType)3, 1.0f);
            chance = rand() % 100;
            if (chance < 50)
                jaw.SetMotionType((EJawType)5);
            else
                jaw.SetMotionType((EJawType)6);
        } else {
            SetExpression((EExpressionType)1, 1.0f);
            chance = rand() % 100;
            if (chance < 30)
                jaw.SetMotionType((EJawType)6);
            else
                jaw.SetMotionType((EJawType)5);
        }
        SetBlink(3);
        break;
    case 2:
        SetExpression((EExpressionType)field_10e8, 1.0f);
        chance = rand() % 100;
        if (chance < 20)
            jaw.SetMotionType((EJawType)3);
        else if (chance < 60)
            jaw.SetMotionType((EJawType)2);
        else
            jaw.SetMotionType((EJawType)6);
        SetBlink(4);
        break;
    case 3:
        chance = rand() % 100;
        if (chance < 50)
            SetExpression((EExpressionType)11, 1.0f);
        else
            SetExpression((EExpressionType)8, 0.7f);
        jaw.SetMotionType((EJawType)1);
        SetBlink(0);
        break;
    case 4:
        SetExpression((EExpressionType)8, 0.7f);
        SetBlink(7);
        jaw.SetMotionType((EJawType)0);
        break;
    case 5:
        chance = rand() % 100;
        if (chance < 20) {
            SetExpression((EExpressionType)8, 0.7f);
            SetBlink(8);
            jaw.SetMotionType((EJawType)4);
        } else if (chance < 60) {
            SetExpression((EExpressionType)8, 0.7f);
            SetBlink(7);
            jaw.SetMotionType((EJawType)0);
        } else {
            SetExpression((EExpressionType)11, 0.8f);
            SetBlink(0);
            jaw.SetMotionType((EJawType)1);
        }
        break;
    default:
        SetExpression((EExpressionType)0, 1.0f);
        jaw.SetMotionType((EJawType)0);
        SetBlink(1);
        break;
    }
}

inline void CSoldierObject::SetExpression(EExpressionType type, float time) {
    if (expression.pending >= 0) {
        expression.currentTime = time;
        expression.currentRate = 0.0f;
        expression.currentBlend = time;
        expression.pendingTime = 0.0f;
        expression.pendingRate = 0.0f;
        expression.current = type;
        expression.pendingBlend = 0.0f;
        expression.pending = -1;
    } else if (expression.current == -1) {
        expression.currentTime = time;
        expression.currentBlend = 0.0f;
        expression.current = type;
        expression.currentRate = time * 0.25f;
    } else if (expression.current != type) {
        expression.pendingTime = time;
        expression.currentRate = -expression.currentBlend * 0.25f;
        expression.pending = type;
        expression.pendingBlend = 0.0f;
        expression.pendingRate = time * 0.25f;
    }
}

inline void CSoldierObject::SetBlink(int state) {
    switch (state) {
    case 0:
        blinkMinInterval = 0.0f;
        blinkHoldTime = 86400.0f;
        blinkMaxInterval = 0.0f;
        blinkCloseTime = 0.0f;
        blinkOpenTime = 0.0f;
        break;
    case 1:
        blinkMinInterval = 2.0f;
        blinkMaxInterval = 4.0f;
        blinkHoldTime = blinkOpenTime = blinkCloseTime = 0.1f;
        break;
    case 6:
        blinkMinInterval = 2.0f;
        blinkMaxInterval = 4.0f;
        blinkCloseTime = 1.5f;
        blinkOpenTime = 0.5f;
        blinkHoldTime = 0.5f;
        break;
    case 2:
    case 3:
        blinkMinInterval = 1.0f;
        blinkMaxInterval = 2.0f;
        blinkHoldTime = blinkOpenTime = blinkCloseTime = 0.017f;
        break;
    case 4:
        blinkMinInterval = 0.5f;
        blinkMaxInterval = 2.0f;
        blinkHoldTime = blinkOpenTime = blinkCloseTime = 0.017f;
        break;
    case 5:
        blinkMinInterval = 2.0f;
        blinkMaxInterval = 6.0f;
        blinkHoldTime = blinkOpenTime = blinkCloseTime = 0.017f;
        break;
    case 8:
        blinkMinInterval = 0.0f;
        blinkHoldTime = 86400.0f;
        blinkMaxInterval = 0.0f;
        blinkCloseTime = 0.0f;
        blinkOpenTime = 0.0f;
        break;
    case 7:
        blinkMinInterval = 0.0f;
        blinkMaxInterval = 0.0f;
        blinkCloseTime = 86400.0f;
        blinkOpenTime = 0.0f;
        blinkHoldTime = 0.5f;
        break;
    default:
        blinkMinInterval = 2.0f;
        blinkMaxInterval = 5.0f;
        blinkHoldTime = blinkOpenTime = blinkCloseTime = 0.017f;
        break;
    }
    blinkTimer = 0.0f;
}

inline float CSoldierObject::RemovedFunction8() const { return 1.0f; } // See RemovedFunction1.

#endif
