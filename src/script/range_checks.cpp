// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptRuntime.h"
#include "ScriptSchedule.h"
#include "SceneNode.h"
#include "TriggerObject.h"
extern "C" float sqrtf(float);

static inline float DotProduct(const CVector3 &a, const CVector3 &b) {
    float result = a.x * b.x;
    result += a.y * b.y;
    result += a.z * b.z;
    return result;
}

bool DoCheckObjectsInsideRange(BSObject *, int first, int second, int inner, int outer, int,
                              int *value, int *delay) {
    CVector3 a, b;
    BSObject *left = (BSObject *)first;
    BSObject *right = (BSObject *)second;
    if (!left || !right)
        return 0;
    if (left->gameObject && left->gameObject->GetSceneNode())
        left->gameObject->GetSceneNode()->GetPosition(a);
    else if (left->nativeObject)
        left->nativeObject->GetPosition(a);
    else
        return 0;
    if (right->gameObject && right->gameObject->GetSceneNode())
        right->gameObject->GetSceneNode()->GetPosition(b);
    else if (right->nativeObject)
        right->nativeObject->GetPosition(b);
    else
        return 0;
    CVector3 delta = a;
    delta -= b;
    float squared = DotProduct(delta, delta);
    if (!(squared <= inner) && !(squared >= outer)) {
        *delay = 0;
        *value = (int)sqrtf(squared);
        return 1;
    }
    return 0;
}

bool DoCheckObjectsOutsideRange(BSObject *, int first, int second, int inner, int outer, int,
                              int *value, int *delay) {
    CVector3 a, b;
    BSObject *left = (BSObject *)first;
    BSObject *right = (BSObject *)second;
    if (!left || !right)
        return 0;
    if (left->gameObject && left->gameObject->GetSceneNode())
        left->gameObject->GetSceneNode()->GetPosition(a);
    else if (left->nativeObject)
        left->nativeObject->GetPosition(a);
    else
        return 0;
    if (right->gameObject && right->gameObject->GetSceneNode())
        right->gameObject->GetSceneNode()->GetPosition(b);
    else if (right->nativeObject)
        right->nativeObject->GetPosition(b);
    else
        return 0;
    CVector3 delta = a;
    delta -= b;
    float squared = delta.LengthSquared();
    if (squared < inner || !(squared <= outer)) {
        *delay = 0;
        *value = (int)sqrtf(squared);
        return 1;
    }
    return 0;
}

extern "C" float cosf(float);

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline void Flatten(CVector3 &v) { v.z = 0.0f; }

bool DoCheckObjectsInsideAngularRange(BSObject *, int first, int second, int degrees, int useZ, int,
                                     int *, int *) {
    BSObject *left = (BSObject *)first;
    BSObject *right = (BSObject *)second;
    ISceneNode *a = left->gameObject->GetSceneNode();
    ISceneNode *b = right->gameObject->GetSceneNode();
    float angle = degrees;
    if (a && b) {
        CVector3 forward;
        a->GetForward(forward);
        CVector3 origin;
        a->GetPosition(origin);
        CVector3 position;
        b->GetPosition(position);
        CVector3 delta;
        delta.x = position.x - origin.x;
        delta.y = position.y - origin.y;
        delta.z = position.z - origin.z;
        // The inside test normalizes in 3D even when it then drops Z.
        Normalize(delta);
        if (!useZ) {
            Flatten(forward);
            Flatten(delta);
        }
        float dot = DotProduct(delta, forward);
        if (dot >= cosf(angle * 0.017453294f))
            return 1;
    }
    return 0;
}

bool DoCheckObjectsOutsideAngularRange(BSObject *, int first, int second, int degrees, int useZ, int,
                                     int *, int *) {
    BSObject *left = (BSObject *)first;
    BSObject *right = (BSObject *)second;
    if (!left || !right || !left->gameObject.Get() || !right->gameObject.Get())
        return 0;
    ISceneNode *a = left->gameObject->GetSceneNode();
    ISceneNode *b = right->gameObject->GetSceneNode();
    float angle = degrees;
    if (a && b) {
        CVector3 forward;
        a->GetForward(forward);
        CVector3 origin;
        a->GetPosition(origin);
        CVector3 position;
        b->GetPosition(position);
        CVector3 delta;
        delta.x = position.x - origin.x;
        delta.y = position.y - origin.y;
        delta.z = position.z - origin.z;
        // The outside test flattens both vectors before normalization.
        if (!useZ) {
            Flatten(forward);
            Flatten(delta);
            Normalize(forward);
        }
        Normalize(delta);
        float dot = DotProduct(delta, forward);
        if (dot < cosf(angle * 0.017453294f))
            return 1;
    }
    return 0;
}
