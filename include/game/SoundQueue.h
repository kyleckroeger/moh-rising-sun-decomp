// AI-assisted view of how the audio lists manage non-trivial values.
// See docs/research/audio-scheduling.md. The inline helper names are descriptive.
#ifndef GAME_SOUND_QUEUE_H
#define GAME_SOUND_QUEUE_H
#include "DwiList.h"

template <class T> inline T *AppendSoundCopy(dwi::list<T> &list, const T &value) {
    dwi::list_node<T> *tail = list.head.prev;
    dwi::list_node<T> *node = list.freeList;
    list.freeList = node->next;
    node->prev = 0;
    node->next = 0;
    new (&node->data) T(value);
    ++list.count;
    tail->next = node;
    node->prev = tail;
    node->next = &list.head;
    list.head.prev = node;
    return &node->data;
}

template <class T> inline dwi::list_iter<T> EraseSoundCopy(dwi::list<T> &list, dwi::list_iter<T> it) {
    dwi::list_node<T> *node = it.node;
    dwi::list_node<T> *next = node->next;
    node->prev->next = next;
    next->prev = node->prev;
    node->data.T::~T();
    list.Free(node);
    --list.count;
    return dwi::list_iter<T>(next);
}

template <class T> static inline void ResetSoundList(dwi::list<T> &list) {
    typedef dwi::list<T> List;
    list.~List();
    List *storage = &list;
    // Preserve the placement-new guard after the old list releases its pool.
    if (storage)
        new (storage) List;
}

class cSoundBuss;
static inline void RemoveOldestBussIfFull(dwi::list<cSoundBuss *> &list) {
    if (list.count == 3)
        list.pop_front();
}
#endif
