// AI-assisted reconstruction from GR8E69 attachobject.cpp, with Medal of Honor: Frontline as a semantic reference. See docs/SceneObjects.md.
#include "profile.h"
#include <map>
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "DwiContainers.h"
#include "Sphere.h"
#include "VolFrustum.h"
#include "SoldierHands.h"
#include "SceneObjects.h"
#include "CameraShake.h"
#include "ScriptRuntime.h"
#include "MatrixProduct.h"

CAttachableObject::CAttachableObject() {
    for (int i = 0; i < 20; ++i) children[i] = 0;
}

int CAttachableObject::GetFreeAttachSlot() {
    ISceneNode **slot = children;
    for (int i = 0; i < 20; i++) {
        if (!*slot++)
            return i;
    }
    return -1;
}
int CAttachableObject::GetFirstChildHandle() {
    ISceneNode **slot = children;
    for (int i = 0; i < 20; i++) {
        if (*slot++)
            return i;
    }
    return -1;
}
int CAttachableObject::GetNextChildHandle(int handle) {
    if ((unsigned int)handle > 19)
        return -1;
    for (int i = handle + 1; i <= 19; i++) {
        if (children[i])
            return i;
    }
    return -1;
}
ISceneNode *CAttachableObject::GetChild(int handle) {
    if ((unsigned int)handle > 19)
        return 0;
    return children[handle];
}

// Records a child in the slot's bookkeeping arrays; the type is 1 static, 2 animated, 3 player.
int CAttachableObject::AttachObject(CStaticObject *object, int node) {
    int result;
    if (object) {
        g_scene.ReOrder(this, object);
        int slot = GetFreeAttachSlot();
        FindAttachNode(node, &childMatrices[slot]);
        children[slot] = object;
        childQueueIdentity[slot] = ((BSObject *)object->GetScriptObject())->queueIdentity;
        childTypes[slot] = 1;
        childNodes[slot] = node;
        g_scene.ExcludeCollision(*this, *object, -1);
        result = 1;
    } else
        result = 0;
    return result;
}

int CAttachableObject::AttachObject(CPlayerObject *player, int node, bool hide) {
    int result;
    if (player) {
        g_scene.ReOrder(this, (ISceneNode *)player);
        int slot = GetFreeAttachSlot();
        FindAttachNode(node, &childMatrices[slot]);
        children[slot] = (ISceneNode *)player;
        childQueueIdentity[slot] = ((BSObject *)((ISceneNode *)player)->GetScriptObject())->queueIdentity;
        childTypes[slot] = 3;
        childNodes[slot] = node;
        player->pathBits.mmgBlocked = 1;
        player->field_d48 = (int)GetScriptObject();
        player->flags.pitchWhileMounted = !hide;
        player->SetHideWeapon(hide);
        g_scene.ExcludeCollision(*this, *(ISceneNode *)player, -1);
        UpdateSingleAttachedObject(slot);
        result = 1;
    } else
        result = 0;
    return result;
}

int CAttachableObject::AttachObject(CAnimObject *object, int node) {
    if (!object)
        return 0;
    g_scene.ReOrder(this, object);
    int slot = GetFreeAttachSlot();
    FindAttachNode(node, &childMatrices[slot]);
    children[slot] = object;
    childQueueIdentity[slot] = ((BSObject *)object->GetScriptObject())->queueIdentity;
    childTypes[slot] = 2;
    childNodes[slot] = node;
    object->SetAttached(this != 0);
    g_scene.ExcludeCollision(*this, *object, -1);
    return 1;
}

static inline void AlignMatrix(CMatrix &matrix, const CMatrix &inverse) {
    CMatrix::s_TempMat = matrix;
    matrix.Multiply(inverse, CMatrix::s_TempMat);
}

int CAttachableObject::AttachAndAlignObject(CAnimObject *object, int node) {
    int result = AttachObject(object, node);
    CMatrix world;
    CMatrix *worldp = &world;
    object->GetTMLocalToWorld(*worldp);
    CMatrix inverse;
    inverse.FastInverse(*worldp);
    for (int i = 0; i < 20; i++) {
        if (children[i] == object)
            AlignMatrix(childMatrices[i], inverse);
    }
    return result;
}

// Descriptive helpers; the flag writes go through bool parameters in the original.
static inline void SetMountBlocked(CPlayerObject &player, bool blocked) {
    player.pathBits.mmgBlocked = blocked;
}

static inline void SetPitchWhileMounted(CPlayerObject &player, bool enabled) {
    player.flags.pitchWhileMounted = enabled;
}

int CAttachableObject::DetachObject(ISceneNode *object) {
    int detached = 0;
    for (int i = 0; i < 20; i++) {
        if (children[i] == object) {
            g_scene.IncludeCollision(*this, *children[i]);
            detached = 1;
            if (childTypes[i] == 2) {
                children[i]->AsAnimObject()->SetAttached(false);
            } else if (childTypes[i] == 3) {
                SetMountBlocked(*children[i]->AsPlayerObject(), false);
                children[i]->AsPlayerObject()->field_d48 = 0;
                SetPitchWhileMounted(*children[i]->AsPlayerObject(), true);
                children[i]->AsPlayerObject()->SetHideWeapon(false);
            }
            children[i] = 0;
            childTypes[i] = 0;
            childNodes[i] = 0;
        }
    }
    return detached;
}

void CAttachableObject::DetachAllObjects() {
    for (int i = 0; i < 20; i++) {
        ISceneNode *child = children[i];
        if (child) {
            g_scene.IncludeCollision(*this, *child);
            if (childTypes[i] == 2) {
                child->AsAnimObject()->SetAttached(false);
            } else if (childTypes[i] == 3) {
                SetMountBlocked(*child->AsPlayerObject(), false);
                SetPitchWhileMounted(*child->AsPlayerObject(), true);
                child->AsPlayerObject()->field_d48 = 0;
                child->AsPlayerObject()->SetHideWeapon(false);
            }
            children[i] = 0;
            childTypes[i] = 0;
            childNodes[i] = 0;
        }
    }
}

void CAttachableObject::Draw(CDrawContext &context) { CStaticObject::Draw(context); }
int CAttachableObject::IsVisible(CDrawContext &context) const { return CStaticObject::IsVisible(context); }

void CAttachableObject::UpdateAttachedObjects() {
    for (int i = 0; i < 20; i++) {
        if (children[i])
            UpdateSingleAttachedObject(i);
    }
}

static inline void SetPosition(CPlayerObject *player, const CVector3 &position) {
    player->field_10a0 = position;
}

static inline void SetAngles(CPlayerObject *player, float pitch, float roll) {
    player->field_10b4 = pitch;
    *(float *)player->unknown_10b8 = roll;
}

static inline void ApplyMount(CMatrix &world, const CMatrix &mount) {
    CMatrix::s_TempMat = world;
    world.Multiply(mount, CMatrix::s_TempMat);
}

void CAttachableObject::UpdateSingleAttachedObject(int index) {
    CMatrix storage;
    CMatrix &world = storage;
    if (childQueueIdentity[index] != ((BSObject *)children[index]->GetScriptObject())->queueIdentity) {
        children[index] = 0;
        return;
    }
    world = transform;
    ApplyMount(world, childMatrices[index]);
    switch (childTypes[index]) {
    case 1:
        ((IMovingSceneNode *)children[index]->AsStaticObject())->SetTMLocalToWorld(world);
        break;
    case 2:
        ((IMovingSceneNode *)children[index]->AsAnimObject())->SetTMLocalToWorld(world);
        break;
    case 3:
        if (children[index]->AsPlayerObject()->flags.pitchWhileMounted) {
            CMatrix inverse;
            inverse.FastInverse(mountBase);
            CMatrix delta;
            MultiplyRows(delta.row, transform, inverse);
            float x, y, z;
            delta.ToEulerXYZ(x, y, z);
            CPlayerObject *rider = children[index]->AsPlayerObject();
            ::SetPosition(rider, world.GetPos());
            children[index]->AsPlayerObject()->field_10b0 = z;
            CPlayerObject *player = children[index]->AsPlayerObject();
            SetAngles(player, y, x);
        } else {
            ((IMovingSceneNode *)children[index]->AsPlayerObject())->SetTMLocalToWorld(world);
        }
        break;
    }
}

void CAttachableObject::BeginUpdate(float dt) { CStaticObject::BeginUpdate(dt); }
void CAttachableObject::UpdateAI(float) {}
void CAttachableObject::CommitAI() {}
void CAttachableObject::AttemptUpdate(float dt) {
    mountBase = transform;
    CStaticObject::AttemptUpdate(dt);
    UpdateAttachedObjects();
}
void CAttachableObject::CommitUpdate() { CStaticObject::CommitUpdate(); }
int CAttachableObject::FindAttachNode(int id, CMatrix *out) {
    AttachMesh *record = *Mesh();
    int count = record->nodeCount;
    AttachMesh::Node *node = record->nodes;
    for (int i = 0; i < count; i++, node++) {
        if (node->id == id) {
            *out = node->matrix;
            return 1;
        }
    }
    return 0;
}
int CAttachableObject::GetObjectType() const { return 1; }
