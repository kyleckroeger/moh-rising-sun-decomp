// AI-assisted reconstruction of GR8E69. See docs/research/scene-constraints.md.
#ifdef DECOMP_COMPARE
#include "SceneNode.h"
#include "DwiSceneSort.h"

typedef ISceneNode::SExtent Extent;
typedef dwi::list<Extent> Extents;
typedef Extents::iterator Cursor;
typedef CScene::UNodePair Pair;
typedef dwi::fast_vec<CScene::SExclusionEntry> Exclusions;
extern bool CmpExtents(const Extent &, const Extent &);
extern bool CmpNodePairs(const Pair &, const Pair &);
extern void SweepExtents(Extents &, dwi::fast_vec<Pair> &, Exclusions &);

static inline void MoveAfter(Cursor &it, Cursor &pos) {
    dwi::list_node<Extent> *before = it.node->prev;
    dwi::list_node<Extent> *after = it.node->next;
    before->next = after;
    after->prev = before;
    it.node->next = pos.node->next;
    pos.node->next->prev = it.node;
    pos.node->next = it.node;
    it.node->prev = pos.node;
}

static inline void SortExtents(Extents &list, bool (*less)(const Extent &, const Extent &)) {
    if (list.count <= 1)
        return;
    Cursor end = list.end();
    Cursor min = list.begin();
    for (Cursor it = min; it != end; ++it)
        if (less(*it, *min))
            min = it;
    MoveAfter(min, end);

    // The first element is now a sentinel. Insert subsequent nodes
    // in place and resume at the successor of the original position.
    while (++min != end) {
        Cursor position = min;
        do {
            position.node = position.node->prev;
        } while (less(*min, *position));
        if (position.node != min.node->prev) {
            Cursor prev(min.node->prev);
            MoveAfter(min, position);
            min = prev;
        }
    }
}

void CScene::SweepAllExtents() {
    pairs0.clear();
    SortExtents(extents0, CmpExtents);
    SweepExtents(extents0, pairs0, exclusions);
    dwi::SortAll(pairs0.begin(), pairs0.end(), CmpNodePairs);
    pairs1.clear();
    SortExtents(extents1, CmpExtents);
    SweepExtents(extents1, pairs1, exclusions);
    dwi::SortAll(pairs1.begin(), pairs1.end(), CmpNodePairs);
}
namespace dwi {
typedef bool (*PairLess)(const Pair &, const Pair &);
extern template void sort_<Pair *, Pair, PairLess>(Pair *, Pair *, PairLess, Pair *);
}
#endif
