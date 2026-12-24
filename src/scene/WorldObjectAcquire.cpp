// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "WorldRequest.h"
#include "GameSettings.h"

struct BSObject;
class TriggerObject;
int BSSendMessage(unsigned short, BSObject *, TriggerObject *, BSObject *, void *);

static inline void SendCompartmentEvent(const unsigned short &event, int index) {
    BSSendMessage(event, 0, 0, 0, (void *)index);
}

void CWorldObject::Acquire(const SAcquireSet &set, bool reset, bool notify) {
    if (!sharedLoaded) {
        sharedLoaded = 1;
        CCompartment::LoadShared();
    }
    if (reset) {
        progress = 0.0f;
        compartmentCount = 0;
    }
    for (unsigned int i = 0; i < 4; i++)
        g_GameSettings.SetCurrentCompartmentID(i, set.compartments[i]);

    WorldRequests::iterator it;
    for (it = Requests(this).begin(); it != Requests(this).end();) {
        WorldRequests::iterator old = it++;
        if ((*old).cancelled)
            continue;
        bool missing = true;
        for (int j = 0; j < 4 && missing; j++)
            missing = (*old).index != set.compartments[j];
        if (missing) {
            if (Requests(this).count < Requests(this).capacity)
                CancelRequest(*old);
            else
                CancelRequestImmediately(old);
        }
    }
    for (WorldCompartments::iterator current = Compartments(this).begin();
         current != Compartments(this).end(); ++current) {
        CCompartment *compartment = *current;
        if (streaming && Requests(this).head.next->data.compartment == compartment)
            continue;
        int index = compartment->index;
        bool missing = true;
        for (int j = 0; j < 4 && missing; j++)
            missing = compartment->index != set.compartments[j];
        compartment->releasePending = missing;
        if (compartment->releasePending != 0)
            SendCompartmentEvent(51, index);
    }
    for (int i = 0; i < 4; i++) {
        int index = set.compartments[i];
        bool pending = false;
        if (!GetCompartment(index)) {
            for (it = Requests(this).begin(); it != Requests(this).end(); ++it) {
                if ((*it).index == index && !(*it).cancelled) {
                    pending = true;
                    break;
                }
            }
            if (!pending)
                StartLoadingCompartment(index);
        }
        if (!pending || notify)
            SendCompartmentEvent(50, index);
    }
}
