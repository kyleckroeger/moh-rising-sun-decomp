// AI-assisted GR8E69 shape reconstruction. See docs/research/ea-shape.md.
#include "EAShape.h"

#if defined(DECOMP_COMPARE)
extern "C" void MEM_fill(void *dst, int value, int length);
int SHAPE_imagesize(int width, int height, int depth, int levels);
int GetNumberOfColours(int depth);

extern "C" void SHAPE_createat(char *end, int width, int height, int depth, int paletteDepth,
                                 int levels, int extra, int info) {
    if (!depth)
        depth = 32;
    EAShapeChunk *current = (EAShapeChunk *)end;
    int type = SHAPE_type(depth);
    MEM_fill(end, 0, 16);
    current->type = type;
    current->width = width;
    current->height = height;
    current->detail.levels = levels;
    end = (char *)current + (16 + SHAPE_imagesize(width, height, depth, levels));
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
#endif
