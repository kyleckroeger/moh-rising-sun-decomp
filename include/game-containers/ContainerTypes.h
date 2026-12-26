// What the remaining container units need to know of AnimShape::InitParams; see docs/GameContainers.md.
// The types whose containers the game files now emit themselves are in those files' own headers.
// Do not combine this with AnimShape.h.
#ifndef MOH_GAME_CONTAINER_TYPES_H
#define MOH_GAME_CONTAINER_TYPES_H

class AnimShape {
public:
    struct InitParams {
        unsigned char unresolved_00[8] __attribute__((aligned(4)));
    };
};
typedef char InitParamsStorage[(sizeof(AnimShape::InitParams) == 8) ? 1 : -1];

#endif
