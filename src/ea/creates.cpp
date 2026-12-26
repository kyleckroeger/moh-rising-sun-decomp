// AI-assisted GR8E69 shape reconstruction. See docs/research/ea-shape.md.
#include "EAShape.h"

extern "C" {
void MEM_fill(void *dst, int value, int length);
int sprintf(char *dst, const char *format, ...);
extern void *(*SHAPE_memallocalign)(const char *, int, int, int, int);
}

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

extern "C" void SHAPE_createat(char *shape, int width, int height, int depth, int paletteDepth,
                               int levels, int extra, int info) {
    EAShapeChunk &image = *(EAShapeChunk *)shape;
    if (!depth)
        depth = 32;
    int type = SHAPE_type(depth);
    MEM_fill(shape, 0, 16);
    image.type = type;
    image.width = width;
    image.height = height;
    image.detail.levels = levels;

    EAShapeChunk *current = &image;
    char *end = (char *)current + (16 + SHAPE_imagesize(width, height, depth, levels));
    if (depth <= 8 && paletteDepth) {
        int colours = GetNumberOfColours(depth);
        int paletteType = SHAPE_cluttype(paletteDepth);
        int bits = paletteDepth == 15 ? 16 : paletteDepth;
        end = (char *)current + ((end - (char *)current + 31) & ~31);
        current->next = end - (char *)current;
        EAShapeChunk *palette = (EAShapeChunk *)end;
        MEM_fill(palette, 0, 16);
        palette->type = paletteType;
        palette->height = 1;
        palette->width = colours;
        if (paletteDepth >= 32) {
            unsigned char *pixels = (unsigned char *)ChunkPixels(palette);
            for (int i = 0; i < colours; ++i) {
                pixels[i * 4 + 3] = i;
                pixels[i * 4 + 2] = i;
                pixels[i * 4 + 1] = i;
                pixels[i * 4] = 255;
            }
        } else {
            MEM_fill((void *)ChunkPixels(palette), -1, colours * bits / 8);
        }
        current = palette;
        end += 16 + colours * bits / 8;
    }

    if (extra) {
        current->next = end - (char *)current;
        MEM_fill(end, 0, extra + 8);
        current = (EAShapeChunk *)end;
        ((int *)current)[1] = extra;
        current->type = 111;
        end += extra + 8;
    }
    if (info) {
        current->next = end - (char *)current;
        MEM_fill(end, 0, info + 16);
        EAShapeChunk *metadata = (EAShapeChunk *)end;
        metadata->type = 105;
        metadata->height = 16;
    }
}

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
