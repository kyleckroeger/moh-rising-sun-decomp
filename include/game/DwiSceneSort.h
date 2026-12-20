// AI-assisted reconstruction of GR8E69. See docs/research/scene-constraints.md.
#ifndef GAME_DWI_SCENE_SORT_H
#define GAME_DWI_SCENE_SORT_H
#pragma interface
#include "DwiContainers.h"

namespace dwi {
template <class T, class Compare>
inline const T &Median(const T &a, const T &b, const T &c, Compare less) {
    if (less(a, b)) {
        if (less(b, c)) return b;
        if (less(a, c)) return c;
        return a;
    }
    if (less(a, c)) return a;
    if (less(b, c)) return c;
    return b;
}

template <class I, class T, class Compare>
inline I Partition(I first, I last, T pivot, Compare less) {
    for (;;) {
        while (less(*first, pivot))
            ++first;
        while (less(pivot, *--last)) {}
        if (last <= first)
            return first;
        Exchange(*first, *last);
        ++first;
    }
}

template <class I, class T, class Compare>
// Leave runs of up to sixteen for the final insertion pass. Recurse on
// the shorter side first, iterating over the longer side in this frame.
inline void sort_(I first, I last, Compare less, T *) {
    while (last - first > 16) {
        T pivot = Median(T(*first), T(*(first + (last - first) / 2)), T(*(last - 1)), less);
        I cut = Partition(first, last, pivot, less);
        if (last - cut <= cut - first) {
            sort_(cut, last, less, (T *)0);
            last = cut;
        } else {
            sort_(first, cut, less, (T *)0);
            first = cut;
        }
    }
}

// After the minimum is at the start, the inner loop can walk back
// without checking a boundary before each comparison.
template <class T, class Compare>
inline void InsertTail(T *it, T *last, Compare less) {
    while (it != last) {
        T value(*it);
        T *out = it++;
        while (less(value, *(out - 1))) {
            *out = *(out - 1);
            --out;
        }
        *out = value;
    }
}

template <class T, class Compare>
inline void SortPrefix(T *first, T *last, Compare less) {
    if (first + 1 >= last)
        return;
    if (first + 2 == last) {
        if (less(*(last - 1), *first))
            Exchange(*first, *(last - 1));
        return;
    }
    for (T *it = last - 1; it != first; --it) {
        if (less(*it, *(it - 1)))
            Exchange(*it, *(it - 1));
    }
    InsertTail(first + 2, last, less);
}

template <class T, class Compare>
inline void SortAll(T *first, T *last, Compare less) {
    if (last - first <= 16)
        SortPrefix(first, last, less);
    else {
        sort_(first, last, less, (T *)0);
        SortPrefix(first, first + 16, less);
        InsertTail(first + 16, last, less);
    }
}
}
#endif
