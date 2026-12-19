// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "WorldRequest.h"
#include "WorldVolume.h"

void CWorldObject::ReleaseAll() {
    for (WorldRequests::iterator it = Requests(this).begin(); it != Requests(this).end();) {
        WorldRequests::iterator old = it++;
        CancelRequestImmediately(old);
    }
    Requests(this).clear();
    for (WorldCompartments::iterator it = Compartments(this).begin(); it != Compartments(this).end(); ++it) {
        CCompartment *compartment = *it;
        CCDBObject *collision = (CCDBObject *)compartment->GetLocalBoundingVolume((ISceneNode::EVolumeType)0);
        if (collision)
            ((CWorldVolume *)worldVolumeStorage)->RemoveSubVolume(*collision);
        CCDBObject *detail = (CCDBObject *)compartment->GetLocalBoundingVolume((ISceneNode::EVolumeType)5);
        if (detail)
            ((CWorldVolume *)worldVolumeStorage)->RemoveSubVolume(*detail);
        // Init takes the block as its name pointer. Return it after destruction.
        void **block = (void **)compartment->name;
        g_cmpFactory.Release(compartment);
        blockPool.Give(block);
    }
    Compartments(this).clear();
}
