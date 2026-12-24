// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "WorldObject.h"
#include "Compartment.h"
#include "WorldVolume.h"

static inline void Advance(CCompartment *const &object, float dt) {
    object->BeginUpdate(dt);
}

void CWorldObject::BeginUpdate(float delta) {
    if (streaming)
        ServiceDataStreamer(delta);
    Advance(CCompartment::GetShared(), delta);
    for (CompartmentIterator i = BeginCompartments(); i != EndCompartments(); ++i)
        Advance(*i, delta);
    CVector3 low, high;
    ((CWorldVolume *)worldVolumeStorage)->CWorldVolume::GetExtents(low, high);
    bounds[0]->key = low.x;
    bounds[2]->key = low.y;
    bounds[1]->key = high.x;
    bounds[3]->key = high.y;
}
