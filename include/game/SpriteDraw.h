// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#ifndef GAME_SPRITE_DRAW_H
#define GAME_SPRITE_DRAW_H
#include "EAGLDraw.h"
#include "Screen.h"
#include "Color.h"
#include "Sprite.h"

// Scoped view of the shape file table. The first entry is a file-relative pointer.
struct ShapeFile {
    unsigned char unknown[20];
    SHAPE *first;
};
struct _spritepolyvert {
    float u, v, x, y, z;
    struct {
        unsigned char r, g, b, a;
    } color;
};

extern CScreen *g_pScreen;
extern EAGL::DrawTextured *pEaglDrawTex;
extern EAGL::DrawGouraud *pEaglDraw;
extern EAGL::PrimitiveType eaglPrimType[6];
extern "C" float floorf(float);

// Reserve 1 KiB for each requested unit and require a strictly positive remainder.
inline bool CanDrawSprite(int vertices) {
    struct Buffer {
        unsigned char *base, *current;
        int size;
    };
    EAGL::Device::Get()->GetCurrentRenderContext();
    Buffer *buffer = (Buffer *)EAGL::RenderContextExtension::GetCurrentVolatileBuffer();
    return buffer->base + buffer->size - vertices * 1024 > buffer->current;
}
#endif
