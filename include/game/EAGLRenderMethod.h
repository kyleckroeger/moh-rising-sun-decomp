// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#ifndef GAME_EAGL_RENDER_METHOD_H
#define GAME_EAGL_RENDER_METHOD_H
#include "EAGLMaterial.h"
#ifdef GAME_WHOLE_FILE
#include "EAGLGCBuffer.h"
#include "EAGLDraw.h"
#include "EAGLDynamicLoader.h"
#endif

namespace EAGLInternal {

#ifdef GAME_WHOLE_FILE
// Every render method keeps one message for its display list and one for each vertex array, in this
// order, but no code tests an address or prints one. The original check must have been empty in this
// build. Its name and parameters are inferred.
inline void CheckAddress(const void *, const char *) {}
#endif

// Each render method has its field names, field sizes and a default PCode. A size is the field's stride:
// 60 is a GeoPrimState, 64 a matrix, 88 a TAR. In the PCode, command 4 marks a texture slot dirty and
// command 3 uploads (parameter, stride) pairs, ended by 255.

// Common submission path: the last step of every block that draws.
static inline void DrawPrimitive(PCodeData &data, StaticData &state) {
    using namespace EAGL;
    TevStage::SetHardware();
    if (!data.drawArrays) {
        CallList(data.displayList, data.displayListSize, data.fastDisplayList);
    } else {
        PrimitiveType primitive;
        state.state->GetPrimitiveType(primitive);
        int count = *(int *)data.parameters[0].value;
        if (gpDisplayList) {
            // Cache a full batch of 8-bit indices, leaving room for the GX header.
            int batch = (gDisplayListSize - 3) / state.attributesPerVertex;
            batch = batch / 12 * 12;
            GeoPrimStateExtension::SetCurrentVertex(state.vertexFormat, 2);
            if (*(int *)gpDisplayList == -1) {
                *gpDisplayList = (unsigned char)primitive;
                *(unsigned short *)(gpDisplayList + 1) = batch;
                unsigned char *dst = gpDisplayList + 3;
                for (unsigned char i = 0; i < batch; ++i)
                    for (int j = 0; j < state.attributesPerVertex; ++j) *dst++ = i;
                while (dst < gpDisplayList + gDisplayListSize) *dst++ = 0;
                DCStoreRange(gpDisplayList, gDisplayListSize);
            }
            int bytes = (batch * state.attributesPerVertex + 34) / 32 * 32;
            bool called = false;
            while (count >= batch) {
                if (called) {
                    CallList(gpDisplayList, bytes, true);
                } else {
                    GXCallDisplayList(gpDisplayList, bytes);
                    called = true;
                }
                int consumed = batch;
                if (primitive == PRIMITIVE_TRIANGLE_STRIP) consumed -= 2;
                RenderMethod::IncrementArrays(consumed);
                count -= consumed;
            }
            // Draw the remaining vertices directly, still with 8-bit indices.
            GXBegin(GX_TRIANGLES, GX_VTXFMT0, 0);
            FIFO8 = (unsigned char)primitive;
            FIFO16 = count;
            unsigned int i;
            int j;
            if (state.attributesPerVertex == 4) {
                for (i = 0; i < (unsigned)count; ++i)
                    FIFO32 = i | (i << 8) | (i << 16) | (i << 24);
            } else if (state.attributesPerVertex == 3) {
                for (i = 0; i < (unsigned)count; ++i) {
                    FIFO16 = i | (i << 8);
                    FIFO8 = i;
                }
            } else if (state.attributesPerVertex == 2) {
                for (i = 0; i < (unsigned)count; ++i) FIFO16 = i | (i << 8);
            } else if (state.attributesPerVertex == 1) {
                for (i = 0; i < (unsigned)count; ++i) FIFO8 = i;
            } else {
                for (i = 0; i < (unsigned)count; ++i)
                    for (j = 0; j < state.attributesPerVertex; ++j) FIFO8 = i;
            }
            count *= state.attributesPerVertex;
            count += 3;
            while (count & 31) {
                FIFO8 = 0;
                ++count;
            }
        } else {
            // With no batch list, submit 16-bit indices to the FIFO.
            GXBegin(GX_TRIANGLES, GX_VTXFMT0, 0);
            FIFO8 = (unsigned char)primitive;
            FIFO16 = count;
            unsigned int i;
            int j;
            if (state.attributesPerVertex == 4) {
                for (i = 0; i < (unsigned)count; ++i) {
                    FIFO32 = i | (i << 16);
                    FIFO32 = i | (i << 16);
                }
            } else if (state.attributesPerVertex == 3) {
                for (i = 0; i < (unsigned)count; ++i) {
                    FIFO32 = i | (i << 16);
                    FIFO16 = i;
                }
            } else if (state.attributesPerVertex == 2) {
                for (i = 0; i < (unsigned)count; ++i) FIFO32 = i | (i << 16);
            } else if (state.attributesPerVertex == 1) {
                for (i = 0; i < (unsigned)count; ++i) FIFO16 = i;
            } else {
                for (i = 0; i < (unsigned)count; ++i)
                    for (j = 0; j < state.attributesPerVertex; ++j) FIFO16 = i;
            }
            count += count;
            count *= state.attributesPerVertex;
            count += 3;
            while (count & 31) {
                FIFO8 = 0;
                ++count;
            }
        }
    }
}

} // namespace EAGLInternal
#endif
