// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "DecalStorage.h"

// This call site uses the variadic convention for the original memset.
extern "C" void *clearDecal(void *, int, unsigned int, ...) __asm__("memset");

Decal *CDecalManager::AcquireDecal(int crc) {
    Decal *decal = 0;
    DecalSet *set;
    for (set = sets.begin(); set != sets.end(); ++set) {
        if (set->resource->data[0]->value == crc) {
            break;
        }
    }
    if (set != sets.end()) {
        if (decalCount == 256) {
            DecalSet *candidate = sets.begin();
            DecalSet *end = sets.end();
            DecalSet *largest = candidate;
            for (; candidate != end; ++candidate) {
                if (largest->decals.size() < candidate->decals.size()) {
                    largest = candidate;
                }
            }
            largest->decals.pop_front();
            --decalCount;
        }
        Decal fresh;
        clearDecal(&fresh, 0, sizeof(fresh));
        set->decals.push_back(fresh);
        decal = &set->decals.back();
        decal->fade = -1.0f;
        decal->set = set;
        ++decalCount;
    }
    return decal;
}
