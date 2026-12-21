// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#include "CompartmentStorage.h"

inline ISceneNode::~ISceneNode() {}
CCompartment::CCompartment()
    : collisionVolume(0), detailVolume(0), index(-1), name(0), primerTable(0), database(0),
      detailDatabase(0), drawEnabled(0), releasePending(0) {
    symbols = 0;
}
CCompartment::~CCompartment() {
    DeInit();
}
