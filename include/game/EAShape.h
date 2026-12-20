// AI-assisted GR8E69 shape reconstruction. See docs/research/ea-shape.md.
#ifndef GAME_EA_SHAPE_H
#define GAME_EA_SHAPE_H

class SHAPE;

// A chunk begins with an 8-bit type and a signed 24-bit relative link.
// Only image chunks have the full 16-byte header.
struct EAShapeChunk {
    unsigned type : 8;
    int next : 24;
    short width, height;
    unsigned unknown;
    union {
        unsigned flags;
        struct {
            unsigned upper : 16;
            unsigned levels : 4;
            unsigned lower : 12;
        } detail;
    };
};

static inline const EAShapeChunk *NextChunk(const EAShapeChunk *chunk) {
    return chunk->next ? (const EAShapeChunk *)((const char *)chunk + chunk->next) : 0;
}

static inline const unsigned char *ChunkPixels(const EAShapeChunk *chunk) {
    const unsigned char *base = (const unsigned char *)chunk;
    if (chunk->flags & 0x10000000)
        return base + *(const int *)(base + 16);
    return base + 16;
}

extern "C" {
int SHAPE_depth(const SHAPE *shape);
int SHAPE_type(int depth);
int SHAPE_cluttype(int depth);
int SHAPE_isclut(int type);
const SHAPE *SHAPE_clut(const SHAPE *shape);
const int *SHAPE_hotspots(const SHAPE *shape);
const char *SHAPE_longname(const SHAPE *shape);
int SHAPE_size(const SHAPE *shape);
int sizerefpack(const unsigned char *stream, int *packedSize);
}

int SHAPE_size(int type, int width, int height, unsigned levels, bool swizzled);
int SHAPE_swizzlesize32(int width, int height);
int SHAPE_swizzlesize16(int width, int height);
int SHAPE_swizzlesize8(int width, int height);
int SHAPE_swizzlesize4(int width, int height);

#endif
