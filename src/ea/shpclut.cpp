// AI-assisted GR8E69 shape reconstruction. See docs/research/ea-shape.md.
#include "EAShape.h"

const SHAPE *SHAPE_clut(const SHAPE *shape) {
    const EAShapeChunk *chunk = (const EAShapeChunk *)shape;
    while (chunk) {
        if (SHAPE_isclut(chunk->type))
            return (const SHAPE *)chunk;
        chunk = NextChunk(chunk);
    }
    return 0;
}
