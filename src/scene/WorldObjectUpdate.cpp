// AI-assisted partial reconstruction from GR8E69. See docs/SceneObjects.md.
#if defined(DECOMP_COMPARE)
#include "WorldObject.h"
#include "Compartment.h"
#include "WorldVolume.h"

void CWorldObject::BeginUpdate(float delta) {
    if (streaming)
        ServiceDataStreamer(delta);
    CCompartment::GetShared()->BeginUpdate(delta);
    for (CompartmentIterator i = BeginCompartments(); i != EndCompartments(); ++i)
        (*i)->BeginUpdate(delta);
    CVector3 low, high;
    ((CWorldVolume *)worldVolumeStorage)->CWorldVolume::GetExtents(low, high);
    bounds[0]->key = low.x;
    bounds[2]->key = low.y;
    bounds[1]->key = high.x;
    bounds[3]->key = high.y;
}
#endif
