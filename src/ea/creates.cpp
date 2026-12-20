// AI-assisted GR8E69 shape reconstruction. See docs/research/ea-shape.md.
#include "EAShape.h"

static int SHAPE_bpctobpp(int depth) {
    if (!depth)
        depth = 32;
    unsigned char type = SHAPE_type(depth);
    return SHAPE_depth((const SHAPE *)&type);
}

static int SHAPE_imagesize(int width, int height, int depth, int levels) {
    int bits = SHAPE_bpctobpp(depth);
    int total = 0;
    int storage = bits == 15 ? 16 : bits;
    if (width <= 0 || width > 65536 || height <= 0 || height > 65536 ||
        (int)((unsigned)width * height) > 1000000000 || !SHAPE_type(bits))
        return 0;

    for (int i = 0; i <= levels; ++i) {
        int w = width >> i;
        int h = height >> i;
        if (w <= 0) w = 1;
        if (h <= 0) h = 1;
        if (total)
            total = (total + 31) & ~31;
        total += ((w * storage + 7) / 8) * h;
        if (w == 1 && h == 1)
            break;
    }
    return total;
}

static int GetNumberOfColours(int depth) {
    switch (depth) {
        case 8: return 256;
        case 4: return 16;
        default: return 0;
    }
}

extern "C" int SHAPE_createsize(int width, int height, int depth, int paletteDepth,
                                 int levels, int extra, int info) {
    int bits = SHAPE_bpctobpp(depth);
    int total = SHAPE_imagesize(width, height, depth, levels);
    total += 16;
    if (bits <= 8 && paletteDepth) {
        if (paletteDepth == 15)
            paletteDepth = 16;
        if (total)
            total = (total + 31) & ~31;
        int palette = 16 + GetNumberOfColours(bits) * paletteDepth / 8;
        total = ((total + 15) & ~15) + palette;
    }
    if (extra)
        total += extra + 8;
    if (info)
        total += info + 16;
    return total;
}
