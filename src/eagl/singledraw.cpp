// EAGL's draw arrays, and the immediate drawing of coloured and textured vertices on top of them. See docs/Rendering.md.
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "EAGLViewPort.h"
#include <dolphin/base/PPCArch.h>

namespace EAGL {
// An allocation keeps its size in the word before it.
static inline void *AllocateDrawBuffer(unsigned int bytes, const char *label) {
    unsigned int *data = (unsigned int *)EAGLInternal::EAGLMalloc(bytes + 4, label);
    *data = bytes;
    return data + 1;
}
static inline void FreeDrawBuffer(void *data) {
    unsigned int *p = (unsigned int *)data - 1;
    EAGLInternal::EAGLFree(p, *p + 4);
}

DrawArray::DrawArray() : primitive(PRIMITIVE_POINT_LIST), geoPrim(0), variables(0),
    parameterCount(0), batches(0), editing(0), count(0), batchLimit(0), step(0),
    unknown_28(0), parameter(-1), overlap(0) {
    model = new DynamicModel;
    displayList = (unsigned char*)EAGLInternal::EAGLMalloc(260, 0);
    *(int*)displayList = -1;
}

DrawArray::~DrawArray() {
    if (variables) {
        unsigned int *allocation = (unsigned int*)variables - 1;
        EAGLInternal::EAGLFree(allocation, *allocation + 4);
    }
    delete model;
    EAGLInternal::EAGLFree(displayList, 260);
}

bool DrawArray::SetGeoPrim(GeoPrim *geo) {
    bool result = false;
    geoPrim = geo;
    model->AddGeoPrim(geo);
    parameterCount = 0;
    while (geoPrim->method->fieldNames[parameterCount])
        parameterCount++;
    unsigned int bytes = parameterCount * sizeof(Variable);
    unsigned int *allocation = (unsigned int*)EAGLInternal::EAGLMalloc(bytes + 4, "mUserVarData");
    *allocation = bytes;
    variables = (Variable*)(allocation + 1);
    if (variables) {
        for (int i = 0; i < parameterCount; i++) {
            variables[i].value = 0;
            variables[i].stride = 0;
            variables[i].count = -1;
        }
        result = true;
    }
    return result;
}

// The explicit 0xa0 comparison is present even though it takes the default path.
static inline void SelectPrimitiveOverlap(DrawArray &array, PrimitiveType type, int sharedVertices = 0) {
    switch ((int)type) {
    case -4:
    case 0x80:
    case PRIMITIVE_TRIANGLE_LIST:
    case 0xa8:
    case PRIMITIVE_POINT_LIST:
        array.overlap = sharedVertices;
        break;
    case PRIMITIVE_TRIANGLE_STRIP:
        sharedVertices = 2;
        array.overlap = sharedVertices;
        break;
    case 0xa0:
        sharedVertices = -1;
        array.overlap = sharedVertices;
        break;
    default:
        sharedVertices = -1;
        array.overlap = sharedVertices;
        break;
    }
}

static inline void SetPrimitiveLimits(DrawArray &array, PrimitiveType type) {
    array.primitive = type;
    array.step = 65535 - array.overlap;
    array.unknown_28 = array.batchLimit = array.step + array.overlap;
}

bool DrawArray::SetPrimitiveType(PrimitiveType type) {
    bool result = false;
    const int &noOverlap = 0;
    SelectPrimitiveOverlap(*this, type, noOverlap);
    if (overlap != -1) {
        SetPrimitiveLimits(*this, type);
        result = true;
    }
    return result;
}

// DrawGouraud and DrawTextured never use the status returned by the public method.
static inline void SetArrayPrimitive(DrawArray &array, PrimitiveType type) {
    SelectPrimitiveOverlap(array, type);
    if (array.overlap != -1) {
        SetPrimitiveLimits(array, type);
    }
}

bool DrawArray::SetParamName(const char *name) {
    parameter = FindParameter(name);
    return parameter != -1;
}

bool DrawArray::SetVar(const char *name, void *value, int stride, int length) {
    return SetVar(FindParameter(name), value, stride, length);
}

bool DrawArray::SetVar(int index, void *value, int stride, int length) {
    bool result = false;
    if (index != -1) {
        if ((unsigned int)value & 3)
            PrintMessage(0, "DrawArray: User Var: %s is not aligned to %d-byte boundary!\n",
                         geoPrim->method->fieldNames[index], 4);
        variables[index].value = value;
        variables[index].stride = stride;
        EAGLInternal::ParameterSlot *slot = &geoPrim->parameters[index];
        if (!stride) {
            slot->value = variables[index].value;
            slot->elementCount = 1;
        } else {
            variables[index].count = length;
        }
        result = true;
    }
    return result;
}

void DrawArray::SetUpGeoPrim(int batch) {
    static int Elem_This[4];
    int start = batch * step;
    Elem_This[0] = count - start;
    if (Elem_This[0] > batchLimit)
        Elem_This[0] = batchLimit;
    EAGLInternal::ParameterSlot *slots = geoPrim->parameters;
    for (int i = 0; i < parameterCount; i++) {
        if (variables[i].stride) {
            slots[i].value = (unsigned char*)variables[i].value + start * variables[i].stride;
            if (variables[i].count == -1)
                slots[i].elementCount = Elem_This[0];
            else
                slots[i].elementCount = variables[i].count;
        }
    }
    if (parameter != -1) {
        slots[parameter].value = Elem_This;
        slots[parameter].elementCount = 1;
    }
}

void DrawArray::BeginEdit() {
    RenderContextExtension::WaitForDrawsToComplete();
    editing = 1;
}

void DrawArray::EndEdit() {
    if (editing) {
        for (int i = 0; i < parameterCount; i++) {
            if (variables[i].stride && variables[i].count > 0) {
                DCStoreRangeNoSync(variables[i].value,
                    geoPrim->method->fieldSizes[i] * variables[i].count);
            }
        }
        GXInvalidateVtxCache();
        PPCSync();
    }
    editing = 0;
}

bool DrawArray::Draw(int vertices) {
    bool result = false;
    if (!editing) {
        count = vertices;
        batches = (vertices - overlap - 1) / step + 1;
        if (*(int*)displayList == -1 || displayList[0] == (unsigned char)primitive) {
            gpDisplayList = displayList;
            gDisplayListSize = 260;
        }
        for (int i = 0; i < batches; i++) {
            SetUpGeoPrim(i);
            model->Draw();
        }
        gpDisplayList = 0;
        gDisplayListSize = 0;
        result = true;
    }
    return result;
}

bool DrawArray::SetLocalMatrix(const MATRIX4 &matrix) {
    model->SetModelMatrix(matrix);
    return true;
}

void DrawGouraud::InternalFlush() {
    if (count) {
        array.Draw(count);
        count = 0;
    }
}

GeoPrimState *DrawGouraud::GetState() {
    return &state;
}

DrawGouraud::DrawGouraud() : positions(0), colours(0), count(0),
    primitive(PRIMITIVE_POINT_LIST) {}

DrawGouraud::~DrawGouraud() {
    if (positions)
        FreeDrawBuffer(positions);
    if (colours)
        FreeDrawBuffer(colours);
}

bool DrawGouraud::Init() {
    positions = (COORD3*)AllocateDrawBuffer(192 * sizeof(COORD3), "EAGL::SingleDraw Coord Buf");
    colours = (Colour*)AllocateDrawBuffer(192 * sizeof(Colour), "EAGL::SingleDraw Colour Buf");
    state.SetPrimitiveType(primitive);
    array.SetGeoPrim(&geo);
    SetArrayPrimitive(array, primitive);
    array.SetParamName("Parameters");
    array.SetVar("Coordinates", positions, sizeof(COORD3), -1);
    array.SetVar("Colours", colours, sizeof(Colour), -1);
    array.SetVar("Parameters", parameterData, 0, -1);
    array.SetVar("State", &state, 0, -1);
    array.SetVar("MVMatrix", ViewPort::gpModelViewProjectionMatrix, 0, -1);
    count = 0;
    return true;
}

void DrawGouraud::Begin(PrimitiveType type) {
    if (type != primitive) {
        InternalFlush();
        primitive = type;
        SetArrayPrimitive(array, primitive);
        state.SetPrimitiveType(primitive);
    }
    array.BeginEdit();
}

void DrawGouraud::End() {
    array.EndEdit();
    InternalFlush();
    if (primitive == PRIMITIVE_TRIANGLE_STRIP || (int)primitive == 0xb0)
        InternalFlush();
}

void DrawGouraud::AddVertex(const COORD3 &position, const Colour &colour) {
    if (count == 192) {
        array.EndEdit();
        InternalFlush();
        array.BeginEdit();
        switch ((int)primitive) {
        case PRIMITIVE_TRIANGLE_STRIP:
            AddVertex(positions[190], colours[190]);
            AddVertex(positions[191], colours[191]);
            break;
        case 0xb0:
            AddVertex(positions[191], colours[191]);
            break;
        }
    }
    positions[count] = position;
    colours[count] = colour;
    ++count;
}

void DrawTextured::InternalFlush() {
    if (count) {
        array.Draw(count);
        count = 0;
    }
}

GeoPrimState *DrawTextured::GetState() {
    return &state;
}

void DrawTextured::SetModelMatrix(const MATRIX4 &matrix) {
    array.SetLocalMatrix(matrix);
}

DrawTextured::DrawTextured() : positions(0), colours(0), texcoords(0), count(0),
    primitive(PRIMITIVE_TRIANGLE_STRIP) {}

DrawTextured::~DrawTextured() {
    if (positions)
        FreeDrawBuffer(positions);
    if (colours)
        FreeDrawBuffer(colours);
    if (texcoords)
        FreeDrawBuffer(texcoords);
}

bool DrawTextured::Init() {
    positions = (COORD3*)AllocateDrawBuffer(192 * sizeof(COORD3), "EAGL::SingleDraw Coord  Buf");
    colours = (Colour*)AllocateDrawBuffer(192 * sizeof(Colour), "EAGL::SingleDraw Colour Buf");
    texcoords = (COORD2*)AllocateDrawBuffer(192 * sizeof(COORD2), "EAGL::SingleDraw UV     Buf");
    state.SetPrimitiveType(primitive);
    array.SetGeoPrim(&geo);
    SetArrayPrimitive(array, primitive);
    array.SetParamName("Parameters");
    array.SetVar("Coordinates", positions, sizeof(COORD3), -1);
    array.SetVar("Colours", colours, sizeof(Colour), -1);
    array.SetVar("UV", texcoords, sizeof(COORD2), -1);
    array.SetVar("Texture", 0, 0, -1);
    array.SetVar("Parameters", parameterData, 0, -1);
    array.SetVar("State", &state, 0, -1);
    array.SetVar("MVMatrix", ViewPort::gpModelViewProjectionMatrix, 0, -1);
    count = 0;
    return true;
}

void DrawTextured::Begin(PrimitiveType type) {
    if (type != primitive) {
        InternalFlush();
        primitive = type;
        SetArrayPrimitive(array, primitive);
        state.SetPrimitiveType(primitive);
    }
    array.BeginEdit();
}

void DrawTextured::End() {
    array.EndEdit();
    InternalFlush();
    if (primitive == PRIMITIVE_TRIANGLE_STRIP || (int)primitive == 0xb0)
        InternalFlush();
}

void DrawTextured::AddVertex(const COORD3 &position, const Colour &colour, const COORD2 &texcoord) {
    if (count == 192) {
        array.EndEdit();
        InternalFlush();
        array.BeginEdit();
        switch ((int)primitive) {
        case PRIMITIVE_TRIANGLE_STRIP:
            AddVertex(positions[190], colours[190], texcoords[190]);
            AddVertex(positions[191], colours[191], texcoords[191]);
            break;
        case 0xb0:
            AddVertex(positions[191], colours[191], texcoords[191]);
            break;
        }
    }
    positions[count] = position;
    colours[count] = colour;
    texcoords[count] = texcoord;
    ++count;
}

void DrawTextured::SetTexture(TAR *texture) {
    InternalFlush();
    array.SetVar("Texture", texture, 0, -1);
}

} // namespace EAGL
