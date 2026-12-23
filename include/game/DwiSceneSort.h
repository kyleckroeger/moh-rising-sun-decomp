// AI-assisted reconstruction of GR8E69. See docs/research/scene-constraints.md.
// The shapes follow the sort in Frontline's scene.cpp (CC0); most names are inferred.
#ifndef GAME_DWI_SCENE_SORT_H
#define GAME_DWI_SCENE_SORT_H
#pragma interface
#include "DwiContainers.h"

namespace dwi {
template <class T, class Compare>
inline T Median(T a, T b, T c, Compare less) {
    if (less(a, b))
        return less(b, c) ? b : (less(a, c) ? c : a);
    else
        return less(a, c) ? a : (less(b, c) ? c : b);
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
        T pivot = Median(*first, *(first + (last - first) / 2), *(last - 1), less);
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

// Something not above value is known to lie before last, so the walk back needs no boundary check.
template <class I, class T, class Compare>
inline void LinearInsert(I last, T value, Compare less) {
    I next = last - 1;
    while (less(value, *next)) {
        *last = *next;
        last = next;
        --next;
    }
    *last = value;
}

template <class I, class Compare, class T>
inline void InsertionSort(I first, I last, Compare less, T *) {
    I i;
    if (first + 1 < last) {
        if (first + 2 == last) {
            if (less(*(last - 1), *first))
                Exchange(*first, *(last - 1));
        } else {
            // Bring the minimum to the start, then insert the rest.
            for (i = last - 1; i != first; --i) {
                I prev = i - 1;
                if (less(*i, *prev)) {
                    T t = *i;
                    *i = *prev;
                    *prev = t;
                }
            }
            for (i = first + 2; i != last; ++i)
                LinearInsert(i, *i, less);
        }
    }
}

template <class T, class Compare>
inline void SortAll(T *first, T *last, Compare less) {
    if (last - first <= 16)
        InsertionSort(first, last, less, (T *)0);
    else {
        sort_(first, last, less, (T *)0);
        T *rest = first + 16;
        InsertionSort(first, rest, less, (T *)0);
        for (; rest != last; ++rest)
            LinearInsert(rest, *rest, less);
    }
}
}
#endif
