// AI-assisted reconstruction of hierAnimobject.cpp from GR8E69, with Medal of Honor: Frontline as a semantic
// reference. Member names are descriptive.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "SceneObjects.h"
#include "ObserverTypes.h"
#include "ScriptTimers.h"

// Method-only views. The animated object carries a second table pointer at +0x38, and the
// skeleton accessor is called through its slot at +0x10; the holder's other slot is a
// placeholder for that position only. The symbol establishes FindAttachPoint's nesting.
namespace EALA {
namespace Character {
class Skeleton {
  public:
    const CMatrix *FindAttachPoint(const char *);
};
}
}
class CSkeletonHolder {
  public:
    virtual void Slot8();
    virtual EALA::Character::Skeleton *GetSkeleton();
};

CHierAnimObject::CHierAnimObject() {}
CHierAnimObject::~CHierAnimObject() {}

void CHierAnimObject::Init(CHierObject *parent, int a, int b, int c, CVector3 &position, CAnimObject *object) {
    animObject = object;
    AttachAnimatedObject();
    CHierObject::Init(parent, a, b, c, position);
}

void CHierAnimObject::CleanUp() {
    ((ISubject *)animObject)->MarkForDestruction(1);
    CHierObject::CleanUp();
}

void CHierAnimObject::Draw(CDrawContext &context) {
    ((ISceneNode *)animObject)->Draw(context);
    for (CHierObject *child = firstChild; child; child = child->nextSibling)
        child->Draw(context);
}

IVolume *CHierAnimObject::GetWorldBoundingVolume(ISceneNode::EVolumeType type) const {
    return ((ISceneNode *)animObject)->GetWorldBoundingVolume(type);
}

void CHierAnimObject::AttemptUpdate(float dt) {
    AttemptUpdateFromMotion(dt);
    ((IMovingSceneNode *)animObject)->SetTMLocalToWorld(transform);
    ((ISceneNode *)animObject)->AttemptUpdate(dt);
    CMatrix attach = *((CSkeletonHolder *)((char *)animObject + 0x38))->GetSkeleton()->FindAttachPoint("JO_gun");
    for (CHierObject *child = firstChild; child; child = child->nextSibling) {
        child->SetAttachPointMatrix(attach);
        child->SetInheritedMatrix(transform);
        child->AttemptUpdate(dt);
    }
    AttemptUpdateOfAttachedObjects();
}

void CHierAnimObject::CommitUpdate() {
    ((ISceneNode *)animObject)->CommitUpdate();
    CHierObject::CommitUpdate();
}

void CHierAnimObject::OnCollision(const CCollision &collision) {
    ((ISceneNode *)animObject)->OnCollision(collision);
    CHierObject::OnCollision(collision);
}

CVector3 CHierAnimObject::GetWorldLinearVelocity() const {
    CVector3 own = CHierObject::GetWorldLinearVelocity();
    CVector3 object = ((ISceneNode *)animObject)->GetWorldLinearVelocity();
    own += object;
    return own;
}

CHierAnimObject::StateDone::StateDone() : event(-1), owner(0) {}

void CHierAnimObject::StateDone::Execute() {
    if (event >= 0)
        BSObjectTriggerEvent(owner->GetScriptObject(), event, 0, 0, true);
}

int CHierAnimObject::SetAnimationState(const char *name, int event) {
    int result;
    if (name) {
        doneState.event = event;
        doneState.owner = root;
        ((CAnimObjectInterface *)animObject)->SetAnimationState(name, &doneState);
        result = 0;
    } else {
        result = 1;
    }
    return result;
}

int CHierAnimObject::FindAttachNode(int, CMatrix *matrix) {
    *matrix = *((CSkeletonHolder *)((char *)animObject + 0x38))->GetSkeleton()->FindAttachPoint("JO_gun");
    return 1;
}

int CHierAnimObject::AttachAnimatedObject() {
    if (!animObject)
        return 0;
    g_scene.ReOrder(this, (ISceneNode *)animObject);
    localTransform.GetSlot(0);
    animObject->SetAttached(this != 0);
    g_scene.ExcludeCollision(*this, *(ISceneNode *)animObject, -1);
    return 1;
}

CAnimObject *CHierAnimObject::AsAnimObject() {
    return animObject;
}

const CAnimObject *CHierAnimObject::AsAnimObject() const {
    return animObject;
}
