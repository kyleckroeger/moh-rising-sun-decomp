// AI-assisted adaptation of CC0 Frontline research, verified against GR8E69.
// See docs/research/frontline-gameplay.md.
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
    float width = sqrtf(right.LengthSquared());
    float height = sqrtf(up.LengthSquared());
    float depth = sqrtf(front.LengthSquared());
    float radius = height;
    if (!(radius >= width))
        radius = width;
    if (!(depth >= radius))
        depth = radius;
    radius = depth;
    CVolSphere *local = (CVolSphere *)AllocateSphereVolume();
    local->SetRadius(radius);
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

    scriptNode.proximityData[1] = 0;
    scriptNode.proximityData[0] = 0;
    scriptNode.proximityData[3] = 0;
    scriptNode.proximityData[2] = 0;
    scriptNode.script = 0;
    scriptNode.sceneNode.Assign((ISceneNode *)this);
    pendingSound = 0;
    drawArgument = 0;
}
