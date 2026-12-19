// AI-assisted adaptation of CC0 Frontline research, verified against GR8E69.
// See docs/research/frontline-gameplay.md.
#ifdef DECOMP_COMPARE
#include "Thrown.h"
#include "Sphere.h"
#include "BSGameObject.h"

extern "C" float sqrtf(float);
void *AllocateSphereVolume();

class CStaticMesh {
  public:
    void GetBasis(CVector3 &, CVector3 &, CVector3 &) const;
    void GetCenter(CVector3 &) const;
};

// The embedded game object has one observer and four proximity words.
struct ThrownGameObject : BSGO_Basic {
    IObserver target;
    int proximity[4];
};

void CThrownObject::Init() {
    CStaticObject::Init();
    lifetime = definition->data->lifetime->value;
    bits.unknown_28 = definition->data->recycled->value != 0;
    lastVelocity.Zero();
    stepVelocity.Zero();
    bits.inContact = 1;
    bits.touched = 0;
    bits.touched2 = 0;
    bits.deleted = 0;
    impactSound = 0;
    bits.marked = 0;
    state = -1;

    CVector3 right, up, front;
    ((CStaticMesh *)model)->GetBasis(right, up, front);
    float a = sqrtf(right.LengthSquared());
    float b = sqrtf(up.LengthSquared());
    float c = sqrtf(front.LengthSquared());
    if (!(b >= a))
        b = a;
    if (!(c >= b))
        c = b;
    CVolSphere *local = (CVolSphere *)AllocateSphereVolume();
    local->SetRadius(c);
    CVector3 center;
    ((CStaticMesh *)model)->GetCenter(center);
    local->center = center;
    SetLocalBoundingVolume((ISceneNode::EVolumeType)3, local);
    SetLocalBoundingVolume((ISceneNode::EVolumeType)0, local);

    CVolSphere *world = (CVolSphere *)AllocateSphereVolume();
    world->radius = local->radius;
    world->center = local->center;
    SetWorldBoundingVolume((ISceneNode::EVolumeType)3, world);
    SetWorldBoundingVolume((ISceneNode::EVolumeType)0, world);

    ThrownGameObject *go = (ThrownGameObject *)scriptNode;
    go->proximity[1] = 0;
    go->proximity[0] = 0;
    go->proximity[3] = 0;
    go->proximity[2] = 0;
    go->script = 0;
    go->target.Assign((ISceneNode *)this);
    drawArgument = 0;
    pendingSound = 0;
}
#endif
