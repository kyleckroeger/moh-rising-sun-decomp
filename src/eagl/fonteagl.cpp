// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLFont.h"
#include "EAGLMaterial.h"
#include <dolphin/gx/GXTransform.h>
#include <dolphin/mtx.h>

extern "C" void *MEM_alloc(const char *, int, int);
namespace EAGL {
struct TextureFormat {
    GXTexFmt gx;
    unsigned char shape;
};
struct PaletteFormat {
    GXTlutFmt gx;
    unsigned char shape;
};

TextureFormat TexConvTable[8] = {
    {GX_TF_I4, 0x10}, {GX_TF_I8, 0x11}, {GX_TF_IA4, 0x12}, {GX_TF_IA8, 0x13},
    {GX_TF_RGB565, 0x15}, {GX_TF_RGB5A3, 0x14}, {GX_TF_RGBA8, 0x16}, {GX_TF_CMPR, 0x1e}
};
PaletteFormat CLUTConvTable[3] = {{GX_TL_IA8, 0x30}, {GX_TL_RGB565, 0x31}, {GX_TL_RGB5A3, 0x32}};

struct IndexedFormat {
    GXCITexFmt gx;
    unsigned char shape;
};
IndexedFormat ITexConvTable[2] = {{GX_TF_C4, 0x18}, {GX_TF_C8, 0x19}};
} // namespace EAGL

using namespace EAGL;

ViewPort *EAGLFont::viewport;
GeoPrimState EAGLFont::savestate;
int EAGLFont::projection;

union FontPort {
    float value;
    unsigned int colour;
};
volatile FontPort fontFifo __attribute__((address(0xcc008000)));

static inline void GlyphVertex(float x, float y, float z, unsigned int color, float u, float v) {
    fontFifo.value = x;
    fontFifo.value = y;
    fontFifo.value = z;
    fontFifo.colour = color;
    fontFifo.value = u;
    fontFifo.value = v;
}

void EAGLFont::drawarray(FONT *font, FONTCHARBUF *entries, int count) {
    FontDrawData *data = DrawData(font);
    GXBegin(GX_QUADS, GX_VTXFMT7, 4 * count);
    for (int i = 0; i < count; ++i, ++entries) {
        FONTCHAR *glyph = entries->glyph;
        float px = entries->x - 0.5f;
        float py = entries->y - 0.5f;
        float x = px + glyph->xoffset * data->scaleX;
        float y = py + glyph->yoffset * data->scaleY;
        float w = (unsigned int)glyph->width + 1.0f;
        float h = (unsigned int)glyph->height + 1.0f;
        float right = x + w * data->scaleX;
        float bottom = y + h * data->scaleY;
        float u = (unsigned int)glyph->textureX + data->offsetX;
        float v = (unsigned int)glyph->textureY + data->offsetY;
        float u0 = (u - 0.5f) * data->invWidth;
        float v0 = (v - 0.5f) * data->invHeight;
        float u1 = (u + w - 0.5f) * data->invWidth;
        float v1 = (v + h - 0.5f) * data->invHeight;
        float z = data->depth;
        unsigned int color = data->color;
        GlyphVertex(x, y, z, color, u0, v0);
        GlyphVertex(right, y, z, color, u1, v0);
        GlyphVertex(right, bottom, z, color, u1, v1);
        GlyphVertex(x, bottom, z, color, u0, v1);
    }
    GXEnd();
}

void EAGLFont::createfont(FONT *font) {
    FontDrawData *data = DrawData(font);
    const SHAPE *shape = (const SHAPE *)((char *)font + font->shapeOffset);
    const SHAPE *palette = SHAPE_clut(shape);
    data->scaleX = 1.0f;
    data->scaleY = 1.0f;
    data->depth = 0.0f;
    data->invWidth = 1.0f / ShapeHeader(shape).width;
    data->invHeight = 1.0f / ShapeHeader(shape).height;
    data->offsetX = 0.0f;
    data->offsetY = 0.0f;
    // Both paths assume supported shape formats.
    if (!palette) {
        unsigned int i;
        for (i = 0; i < 8; ++i)
            if (TexConvTable[i].shape == ShapeHeader(shape).format)
                break;
        if (!data->states)
            data->states = (FontStates *)MEM_alloc("FONT::GCHW_FONT_STATES", 80, 0);
        GXInitTexObj(&data->states->texture, (void *)ShapePixels(shape), ShapeHeader(shape).width,
                     ShapeHeader(shape).height, TexConvTable[i].gx, GX_CLAMP, GX_CLAMP, GX_FALSE);
    } else {
        unsigned int i, j;
        for (i = 0; i < 2; ++i)
            if (ITexConvTable[i].shape == ShapeHeader(shape).format)
                break;
        for (j = 0; j < 3; ++j)
            if (CLUTConvTable[j].shape == ShapeHeader(palette).format)
                break;
        if (!data->states)
            data->states = (FontStates *)MEM_alloc("FONT::GCHW_FONT_STATES", 80, 0);
        GXTexObj *texture = &data->states->texture;
        GXTlutObj *tlut = &data->states->palette;
        GXInitTexObjCI(texture, (void *)ShapePixels(shape), ShapeHeader(shape).width,
                       ShapeHeader(shape).height, ITexConvTable[i].gx, GX_CLAMP, GX_CLAMP, GX_FALSE, 0);
        GXInitTlutObj(tlut, (void *)ShapePixels(palette), CLUTConvTable[j].gx, ShapeHeader(palette).width);
    }
    data->states->shape = shape;
    data->states->clut = palette;
}

void EAGLFont::startdraw(FONT *font) {
    FontDrawData *data = DrawData(font);
    viewport = Device::Get()->GetCurrentContext()->GetCurrentViewPort();
    (GeoPrimStateValues &)savestate.extension = GeoPrimStateExtension::gCurrentState;
    GeoPrimState state;
    state.SetPrimitiveType((PrimitiveType)GX_QUADS);
    state.SetCullEnable(false);
    if (!font->field4c) {
        state.extension.SetZWritesEnable(false);
        state.SetDepthTestMethod((DepthTestMethod)GX_ALWAYS);
    }
    state.extension.Use();
    projection = viewport->GetProjectionType();
    Mtx44 matrix;
    float unused, width, height;
    viewport->GetShape(unused, unused, width, height, unused, unused);
    if (!viewport->privateData.unknown_194) {
        C_MTXOrtho(matrix, 0.0f, height, 0.0f, width, 0.0f, 1.0f);
        GXSetProjection(matrix, GX_ORTHOGRAPHIC);
    }
    GXSetCurrentMtx(GX_IDENTITY);
    GeoPrimStateExtension::SetCurrentVertex(0x5200, 1);
    GeoPrimStateExtension::SetAttributeFormat(7, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GeoPrimStateExtension::SetAttributeFormat(7, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GeoPrimStateExtension::SetAttributeFormat(7, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetNumTevStages(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumTexGens(1);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_NONE);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);

    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    if (!font->field48)
        GXInitTexObjLOD(&data->states->texture, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    else
        GXInitTexObjLOD(&data->states->texture, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    if (data->states->clut)
        GXLoadTlut(&data->states->palette, 0);
    GXLoadTexObj(&data->states->texture, GX_TEXMAP0);
}

// Stand-in for code that the linker dropped. The four names stand here in the pool; they read like the profiler's regions.
void EAGLFont::UnknownProfile() {
    PrintMessage(0, "Start Font Draw");
    PrintMessage(0, "Draw Char");
    PrintMessage(0, "Draw Char Array");
    PrintMessage(0, "End Font Draw");
}

void EAGLFont::draw(FONT *font, const FONTCHAR *glyph, float x, float y) {
    FONTCHARBUF entry;
    entry.glyph = (FONTCHAR *)glyph;
    entry.x = x;
    entry.y = y;
    drawarray(font, &entry, 1);
}

void EAGLFont::destroyfont(FONT *font) {
    FontDrawData *data = DrawData(font);
    if (data->states) {
        MEM_free(data->states);
        data->states = 0;
    }
}

void EAGLFont::enddraw(FONT *) {
    if (!viewport->privateData.unknown_194) {
        if (!projection)
            GXSetProjection(viewport->privateData.projectionMatrix, GX_PERSPECTIVE);
        else
            GXSetProjection(viewport->privateData.projectionMatrix, GX_ORTHOGRAPHIC);
    }
    GeoPrimStateExtension::gStateInitialized = false;
    savestate.extension.Use();
}
