// AI-assisted GR8E69 shape reconstruction. See docs/research/ea-shape.md.
#include "EAShape.h"

const char *SHAPE_longname(const SHAPE *shape) {
    const EAShapeChunk *chunk = (const EAShapeChunk *)shape;
    while (chunk) {
        if (chunk->type == 112)
            return (const char *)chunk + 4;
        chunk = NextChunk(chunk);
    }
    return 0;
}
