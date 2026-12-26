#ifndef GAME_FE_OBJECT_CALLBACKS_H
#define GAME_FE_OBJECT_CALLBACKS_H
// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#pragma interface
#include "FEPackage.h"

inline PackageInitStateCB::~PackageInitStateCB() {}

inline FEFindByHash::~FEFindByHash() {}

inline int FEFindByHash::Callback(FEObject *object) {
    if (object->hash == hash) {
        found = object;
        return 0;
    }
    return 1;
}

inline FEFindByGUID::~FEFindByGUID() {}

inline int FEFindByGUID::Callback(FEObject *object) {
    if (object->guid == guid) {
        found = object;
        return 0;
    }
    return 1;
}

inline ResourceConnector::~ResourceConnector() {}
#endif
