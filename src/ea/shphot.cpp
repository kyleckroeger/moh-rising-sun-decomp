// AI-assisted GR8E69 shape reconstruction. See docs/research/ea-shape.md.
#include "EAShape.h"

const int *SHAPE_hotspots(const SHAPE *shape) {
    const EAShapeChunk *chunk = (const EAShapeChunk *)shape;
    while (chunk) {
        if (chunk->type == 124)
            return (const int *)chunk + 2;
        chunk = NextChunk(chunk);
    }
    return 0;
}
