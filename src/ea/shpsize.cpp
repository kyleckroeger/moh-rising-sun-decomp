// AI-assisted GR8E69 shape reconstruction. See docs/research/ea-shape.md.
#include "EAShape.h"

int SHAPE_size(int type, int width, int height, unsigned levels, bool swizzled) {
    EAShapeChunk header;
    header.type = type;
    int total = 0;
    int depth = SHAPE_depth((const SHAPE *)&header);
    if (depth == 15)
        depth = 16;
    unsigned i;
    if (swizzled) {
        for (i = 0; i <= levels; ++i) {
            switch (depth) {
                case 32: total += SHAPE_swizzlesize32(width >> i, height >> i); break;
                case 15: case 16: total += SHAPE_swizzlesize16(width >> i, height >> i); break;
                case 8: total += SHAPE_swizzlesize8(width >> i, height >> i); break;
                case 4: total += SHAPE_swizzlesize4(width >> i, height >> i); break;
            }
        }
    } else {
        for (i = 0; i <= levels; ++i) {
            int w = width >> i;
            int h = height >> i;
            if (w <= 0) w = 1;
            if (h <= 0) h = 1;
            if (type == 30) {
                w = (w + 7) & ~7;
                h = (h + 7) & ~7;
            }
            if (total)
                total = (total + 31) & ~31;
            total += ((w * depth + 7) / 8) * h;
        }
    }
    if (total)
        total += 16;
    return total;
}

extern "C" unsigned int strlen(const char *);

int SHAPE_size(const SHAPE *shape) {
    const EAShapeChunk *chunk = (const EAShapeChunk *)shape;
    int total = 0;
    switch (chunk->type) {
        case 112: return strlen((const char *)chunk + 4) + 5;
        case 111: return ((const int *)chunk)[1] + 8;
        case 124: return ((const int *)chunk)[1] * 8 + 8;
        case 105:
            if (chunk->height & 16)
                return (unsigned short)chunk->width + 16;
            return 16;
    }
    if (chunk->type & 128) {
        int packedSize = 0;
        if (sizerefpack(ChunkPixels(chunk), &packedSize))
            total = packedSize + 16;
    } else {
        total = SHAPE_size(chunk->type, chunk->width, chunk->height,
                           (chunk->flags >> 12) & 15, (chunk->flags >> 29) & 1);
    }
    return total;
}
