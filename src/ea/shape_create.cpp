// AI-assisted GR8E69 shape reconstruction. See docs/research/ea-shape.md.
#include "EAShape.h"

extern "C" {
int sprintf(char *dst, const char *format, ...);
extern void *(*SHAPE_memallocalign)(const char *, int, int, int, int);
}

extern "C" int SHAPE_createsize(int width, int height, int depth, int paletteDepth,
                                 int levels, int extra, int info);
extern "C" void SHAPE_createat(char *end, int width, int height, int depth, int paletteDepth,
                                 int levels, int extra, int info);

extern "C" SHAPE *SHAPE_create(int width, int height, int depth, int paletteDepth,
                                int levels, int flags, int extra, int info) {
    SHAPE *shape = 0;
    int size = SHAPE_createsize(width, height, depth, paletteDepth, levels, extra, info);
    if (size) {
        char name[16];
        sprintf(name, "SHP%dx%dx%d", width, height, depth);
        shape = (SHAPE *)SHAPE_memallocalign(name, size, 0, 16, flags);
        if (shape)
            SHAPE_createat((char *)shape, width, height, depth, paletteDepth, levels, extra, info);
    }
    return shape;
}
