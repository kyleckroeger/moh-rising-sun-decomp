// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "DecalStorage.h"

inline ISceneNode::~ISceneNode() {}

CDecalManager::CDecalManager() {
    decalCount = 0;
}
CDecalManager::~CDecalManager() {
    for (DecalSet *set = sets.begin(); set != sets.end(); ++set) {
        delete set->texture;
    }
}
