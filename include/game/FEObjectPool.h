// FEng's pooled allocation: nodes of fixed-size object arrays kept on a static list. FEPoolNode's
// name and arguments come from its table symbols, the file name from allocation labels. Member and
// method names are descriptive.
#ifndef GAME_FE_OBJECT_POOL_H
#define GAME_FE_OBJECT_POOL_H
#include "FEList.h"

template <class T, int N> class FEPoolNode : public FEMinNode {
  public:
    T objects[N];       // +0x0c
    FEMinList freeList;
    int used;
    FEPoolNode() : used(0) {
        for (int i = 0; i < N; i++) freeList.AddTail(&objects[i]);
    }
    virtual ~FEPoolNode();
    bool Contains(void *p) const { return p >= objects && p < objects + N; }
};

// Free-list entries belong to the embedded array. Unlink them before
// destroying the list, then let the array destroy all its elements.
template <class T, int N> FEPoolNode<T, N>::~FEPoolNode() {
    while (freeList.count)
        freeList.RemHead();
}
#endif
