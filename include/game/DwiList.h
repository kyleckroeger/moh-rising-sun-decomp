// AI-assisted reconstruction; the header name is a project choice. The dwi containers with placement new.
#ifndef GAME_DWILIST_H
#define GAME_DWILIST_H
#include "PlacementNew.h"
#include "DwiContainers.h"

namespace dwi {
template <class T> static inline void ResetList(dwi::list<T> &list) {
    typedef dwi::list<T> List;
    List *storage = &list;
    storage->~List();
    new (storage) List; // with the address check that placement new brings along
}
} // namespace dwi
#endif
