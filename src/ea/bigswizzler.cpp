// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "BigSwizzler.h"
#include <dolphin/gx/GXGet.h>
#include "Rcmp.h"
#include <dolphin/os/OSCache.h>

struct tTileSize2d {
    unsigned long tileWidth, tileHeight;
    unsigned long width, height;
    unsigned long columns, rows;
    unsigned long pixelsPerTile;
};

struct tPixAdr2d {
    unsigned long x, y;
};

static void CON_tTileSize2d(tTileSize2d *s, unsigned long tw, unsigned long th, unsigned long w, unsigned long h) {
    s->tileWidth = tw;
    s->tileHeight = th;
    s->width = w;
    s->height = h;
    s->columns = (s->width + (s->tileWidth - 1)) / tw;
    s->rows = (s->height + (s->tileHeight - 1)) / th;
    s->pixelsPerTile = tw * th;
}

static void CON_tPixAdr2d(tPixAdr2d *p, unsigned long x, unsigned long y, tTileSize2d *s) {
    unsigned long pixel = y * s->width + x;
    unsigned long tile = pixel / s->pixelsPerTile;
    unsigned long row = (pixel % s->pixelsPerTile) / s->tileWidth;
    unsigned long blockY = y / s->tileHeight;
    unsigned long column = tile % s->columns;
    unsigned long inTile = x % s->tileWidth;
    p->x = inTile + column * s->tileWidth;
    p->y = row + blockY * s->tileHeight;
}

static int GC_swizzleGetPixelOffset16(int x, int y, int width) {
    int block = (y >> 2) * ((width + 3) >> 2) + (x >> 2);
    return (block << 5) + (((y & 3) << 3) + ((x & 3) << 1));
}

void DELETE_tBigSwizzler(tBigSwizzler *s) {
    RCMP::rcmp_sys.release(s->tiles.pixels);
    RCMP::rcmp_sys.release(s->offsets.pixels);
    RCMP::rcmp_sys.release(s);
}

tBigSwizzler *NEW_tBigSwizzlerTexture(GXTexObj *texture) {
    unsigned long tw = 0, th = 0;
    unsigned long w = GXGetTexObjWidth(texture);
    unsigned long h = GXGetTexObjHeight(texture);
    switch (GXGetTexObjFmt(texture)) {
    case GX_TF_I4:
    case GX_TF_C4:
        tw = 8;
        th = 8;
        break;
    case GX_TF_I8:
    case GX_TF_IA4:
    case GX_TF_C8:
        tw = 8;
        th = 4;
        break;
    case GX_TF_IA8:
    case GX_TF_RGB565:
    case GX_TF_RGB5A3:
        tw = 4;
        th = 4;
        break;
    }
    tTileSize2d size;
    tPixAdr2d p;
    unsigned long y;
    CON_tTileSize2d(&size, tw, th, w, h);
    const char *name = "VD::tBigSwizzler";
    tBigSwizzler *s = (tBigSwizzler *)RCMP::rcmp_sys.allocate(name, 96, 0, 0, (int)RCMP::rcmp_sys.field8);
    s->tileWidth = tw;
    s->tileHeight = th;
    s->tiles.width = w;
    s->tiles.height = th;
    s->tiles.pixels = (SwizzlePair *)RCMP::rcmp_sys.allocate(name, w * th * 2, 0, 0, (int)RCMP::rcmp_sys.field8);
    s->offsets.width = w;
    s->offsets.height = th;
    s->offsets.pixels = (SwizzlePair *)RCMP::rcmp_sys.allocate(name, w * th * 2, 0, 0, (int)RCMP::rcmp_sys.field8);

    for (y = 0; y < s->tiles.height; ++y) {
        for (unsigned long x = 0; x < s->tiles.width; ++x) {
            CON_tPixAdr2d(&p, x, y, &size);
            int i = GC_swizzleGetPixelOffset16(x, y, s->offsets.width) / 2;
            SwizzlePair *out = s->tiles.pixels + i;
            out->x = p.x / tw;
            out->y = p.y / th;
        }
    }
    GXInitTexObj(&s->tiles.texture, s->tiles.pixels, s->tiles.width, s->tiles.height, GX_TF_IA8, GX_CLAMP, GX_REPEAT, GX_FALSE);
    GXInitTexObjLOD(&s->tiles.texture, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    for (y = 0; y < s->offsets.height; ++y) {
        for (unsigned long x = 0; x < s->offsets.width; ++x) {
            CON_tPixAdr2d(&p, x, y, &size);
            int i = GC_swizzleGetPixelOffset16(x, y, s->offsets.width) / 2;
            SwizzlePair *out = s->offsets.pixels + i;
            out->x = p.x % tw;
            out->y = (p.y % th) - y + 128;
        }
    }
    GXInitTexObj(&s->offsets.texture, s->offsets.pixels, s->offsets.width, s->offsets.height, GX_TF_IA8, GX_CLAMP, GX_REPEAT, GX_FALSE);
    GXInitTexObjLOD(&s->offsets.texture, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    DCFlushRange(s->tiles.pixels, s->tiles.width * s->tiles.height * 2);
    DCFlushRange(s->offsets.pixels, s->offsets.width * s->offsets.height * 2);
    return s;
}
