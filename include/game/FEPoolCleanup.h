#ifndef GAME_FE_POOL_CLEANUP_H
#define GAME_FE_POOL_CLEANUP_H
// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "FEObjectPool.h"

// Free-list entries belong to the embedded array. Unlink them before
// destroying the list, then let the array destroy all its elements.
template <class T, int N> FEPoolNode<T, N>::~FEPoolNode() {
    while (freeList.count)
        freeList.RemHead();
}
#endif
