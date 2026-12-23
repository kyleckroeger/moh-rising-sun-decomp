// AI-assisted reconstruction of GR8E69. See docs/research/scene-constraints.md.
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

static inline void Link(dwi::list_node<Extent> *a, dwi::list_node<Extent> *b) {
    a->next = b;
    b->prev = a;
}

static inline void SortExtents(Extents &list, bool (*less)(const Extent &, const Extent &)) {
    if (list.count > 1) {
        Cursor end = list.end();
        Cursor min = list.begin();
        Cursor it = min;
        for (; it != end; ++it)
            if (less(*it, *min))
                min = it;
        Link(min.node->prev, min.node->next);
        Link(min.node, list.head.next);
        Link(&list.head, min.node);

        // The first element is now a sentinel: insert each later node behind the last one not above it.
        for (++min; min != end; ++min) {
            it = min;
            do {
                --it;
            } while (less(*min, *it));
            if (it.node != min.node->prev) {
                Link(min.node->prev, min.node->next);
                Link(min.node, it.node->next);
                Link(it.node, min.node);
                min = it;
            }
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
