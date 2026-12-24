// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#ifndef GAME_AI_FILTER_STORAGE_H
#define GAME_AI_FILTER_STORAGE_H
#include "AIDoodad.h"

// The soldier and tank have space after the filter. The player allocates separately.
enum AIObjectStorage { EmbeddedAIObject, SeparateAIObject };

static inline void *FilterObjectStorage(CAIFilterObject *filter, AIObjectStorage storage) {
    unsigned int place = (unsigned int)filter + sizeof(CAIFilterObject);
    if (place & 15)
        place = (place & ~15u) + 16;
    return storage == EmbeddedAIObject ? (void *)place : 0;
}

#endif
