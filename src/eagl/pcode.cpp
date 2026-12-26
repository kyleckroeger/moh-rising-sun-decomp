// The interpreter for a render method's draw code. See docs/research/eagl-frame-setup.md.
#include "EAGLDraw.h"
#include "EAGLGCBuffer.h"
#include "EAGLRenderContext.h"

using namespace EAGL;
namespace EAGLInternal {
extern unsigned char pcodestride[];

static inline void AlignBuffer(GCBuffer *buffer) {
    unsigned int remainder = (unsigned int)buffer->current & 31;
    if (remainder)
        buffer->current += 32 - remainder;
}

void ProcessPCode(PCodeData &data, GeoPrim *primitive, int blockParameter) {
    data.parameters = primitive->parameters;
    data.drawArrays = false;
    data.formatDirty = (int)data.identifier != GeoPrim::gLastIdentifier;
    GeoPrim::gLastIdentifier = (int)data.identifier;
    data.fastDisplayList = true;
    for (int i = 23; i >= 0; --i)
        data.index8[i] = 0;
    if (data.formatDirty) {
        for (int i = 7; i >= 0; --i)
            data.textureDirty[i] = true;
        if (RenderMethod::gCleanUpFunction) {
            RenderMethod::gCleanUpFunction();
            RenderMethod::gCleanUpFunction = 0;
        }
    } else {
        for (int i = 7; i >= 0; --i)
            data.textureDirty[i] = false;
    }

    GCBuffer *buffer = (GCBuffer *)RenderContextExtension::GetCurrentVolatileBuffer();
    unsigned int uploadBytes = 0;
    unsigned char *code = primitive->pcode;
    if (!code) {
        code = data.defaultPCode;
        data.drawArrays = true;
    }
    data.variationCode = 0;
    char *next;
    while (*code) {
        switch (*code) {
        // Offset a parameter for this variation. The render method undoes the patch.
        case 2: {
            if (!data.variationCode)
                data.variationCode = code;
            data.parameters[code[1]].value = (char *)data.parameters[code[1]].value +
                                             *(int *)(code + 2) * CurrentVariation;
            code += 6;
            break;
        }
        // Pack changed streams into a single data-stuffing pass.
        case 3: {
            AlignBuffer(buffer);
            next = buffer->current;
            char *start = next;
            unsigned char *uploads = code + 1;
            if (data.formatDirty) {
                for (unsigned char i = 0; i < data.numVolatiles; ++i)
                    data.lastVolatileSource[i] = 0;
            }
            code = uploads;
            unsigned int sizes[64];
            int i;
            for (i = 0; code[2 * i] != 0xff; ++i) {
                if (data.lastVolatileSource[i] != data.parameters[code[2 * i]].value) {
                    sizes[i] = data.parameters[code[2 * i]].elementCount * code[2 * i + 1];
                    uploadBytes += sizes[i];
                    data.volatileData[i] = next;
                    next += sizes[i];
                }
            }
            if (uploadBytes) {
                RenderContextExtension::StartDataStuffing(start, uploadBytes);
                for (i = 0; uploads[2 * i] != 0xff; ++i) {
                    if (data.lastVolatileSource[i] != data.parameters[uploads[2 * i]].value) {
                        RenderContextExtension::StuffData(data.parameters[uploads[2 * i]].value, sizes[i]);
                        data.lastVolatileSource[i] = data.parameters[uploads[2 * i]].value;
                    }
                }
                RenderContextExtension::StopDataStuffing();
                buffer->current += uploadBytes;
            }
            code = uploads + (2 * i + 2);
            break;
        }
        // Reserve aligned blocks with an immediate element count.
        case 5: {
            AlignBuffer(buffer);
            next = buffer->current;
            ++code;
            unsigned int bytes = 0;
            int i = 0;
            unsigned char *item = code;
            code += 3;
            while (*(unsigned short *)item) {
                data.noUploadsConstantSize[i++] = (int)next;
                unsigned int size = *(unsigned short *)item * item[2];
                size = (size + 31) & ~31;
                next += size;
                bytes += size;
                item = code;
                code += 3;
            }
            buffer->current += bytes;
            break;
        }
        // Read the element count from the referenced parameter instead.
        case 6: {
            AlignBuffer(buffer);
            next = buffer->current;
            ++code;
            unsigned int bytes = 0;
            int i = 0;
            unsigned char *item = code;
            code += 2;
            while (*item != 0xff) {
                data.noUploadsVariableSize[i++] = (int)next;
                unsigned int count = ((unsigned int *)data.parameters[*item].value)[1];
                unsigned int size = count * item[1];
                size = (size + 31) & ~31;
                next += size;
                bytes += size;
                item = code;
                code += 2;
            }
            buffer->current += bytes;
            break;
        }
        // Force a texture update even when the material is unchanged.
        case 4:
            data.textureDirty[code[1]] = true;
            data.fastDisplayList = false;
            code += 2;
            break;
        // Read the embedded display-list pointer and size.
        case 7:
            data.displayList = *(void **)(code + 1);
            data.displayListSize = *(unsigned int *)(code + 5);
            code += 9;
            break;
        // Select one-byte indices for this GX attribute.
        case 8:
            data.index8[code[1]] = 1;
            code += 2;
            break;
        default:
            code += pcodestride[*code];
        }
    }

    if (blockParameter == -1)
        data.block = 0;
    else
        data.block = *(short *)data.parameters[blockParameter].value;
    data.resetState = data.formatDirty || data.block != GeoPrim::gLastCompBlockIdx;
    if (data.fastDisplayList)
        data.fastDisplayList = !data.resetState;
    GeoPrim::gLastCompBlockIdx = data.block;
}
} // namespace EAGLInternal
