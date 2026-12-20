// AI-assisted GR8E69 reconstruction. See docs/research/compartment-instances.md.
#include "CompartmentInstance.h"
#include "CompartmentInstanceData.h"

void CCompartment::InitInstances(CRtcFile *file) {
    int count = primerTable->instances->count;
    if (!count)
        return;
    instanceModels.reserve(count);
    int key = primerTable->models->count;
    for (int i = 0; i < count; ++i) {
        CInstanceModel instance;
        instanceModels.push_back(instance);
        instanceModels[i].LoadInstDef(primerTable->instances->entries[i], key, file, primerTable);
        ++key;
    }
}
