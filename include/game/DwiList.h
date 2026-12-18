// AI-assisted reconstruction; the header name is a project choice. The dwi containers with placement new.
#ifndef GAME_DWILIST_H
#define GAME_DWILIST_H
#include "PlacementNew.h"
#include "DwiContainers.h"

namespace dwi {
template <class T> static inline void ResetList(dwi::list<T> &list) {
    typedef dwi::list<T> List;
    list.~List();
    List *storage = &list;
    // Preserve the placement-new guard after the old list releases its pool.
    if (storage)
        new (storage) List;
}
} // namespace dwi
#endif
