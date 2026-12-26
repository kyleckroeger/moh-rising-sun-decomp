#ifndef GAME_EAGL_DRAW_H
#define GAME_EAGL_DRAW_H
#include "EAGLMaterial.h"
extern "C" int strcmp(const char*, const char*);

// Buffer views follow the original access widths. See docs/Rendering.md.
struct COORD2 { float x, y; };

namespace EAGLInternal {
extern MATRIX4 gGlobalModelMatrix;
extern MATRIX4 gGlobalViewProjectionMatrix;
extern MATRIX4 gGlobalModelViewProjectionMatrix;
extern MATRIX4 gGlobalModelViewMatrix;
}

namespace EAGL {
class DrawArray;
class DynamicModel {
public:
    MATRIX4 transform;
    int unknown_40;
    int capacity;
    int count;
    GeoPrim** primitives;
    DrawArray** arrays;
    unsigned char unknown_54[4]; // 88 bytes allocated in DrawArray::DrawArray.
    DynamicModel();
    ~DynamicModel();
    static void* operator new(unsigned int n) { return EAGLInternal::EAGLMalloc(n, 0); }
    static void operator delete(void* p, unsigned int n) { EAGLInternal::EAGLFree(p, n); }
    int AddGeoPrim(GeoPrim*);
    void Draw();
    void SetModelMatrix(const MATRIX4&);
};

class GeoPrim {
public:
    static int gLastIdentifier;
    static int gLastCompBlockIdx;
    int Optimize(int);
    RenderMethod* method;
    unsigned char* pcode;
    EAGLInternal::ParameterSlot parameters[1]; // Variable-length tail.
};

// Single-draw primitives bind the model-view matrix in slot one.
class SingleDrawPrim : public GeoPrim {
public:
    EAGLInternal::ParameterSlot modelViewMatrix;
    SingleDrawPrim(RenderMethod*);
};

class DrawArray {
public:
    struct Variable {
        void* value;
        int stride, count;
    };

    int primitive;
    DynamicModel* model;
    GeoPrim* geoPrim;
    Variable* variables;
    int parameterCount;
    int batches;
    int editing;
    int count;
    int batchLimit;
    int step;
    int unknown_28;
    int parameter;
    int overlap;
    int unknown_34; // Count supplied by DynamicModel::Draw.
    unsigned char* displayList;

    DrawArray();
    ~DrawArray();
    static void operator delete(void* p, unsigned int n) { EAGLInternal::EAGLFree(p, n); }
    bool SetGeoPrim(GeoPrim*);
    bool SetPrimitiveType(PrimitiveType);
    int FindParameter(const char*);
    bool SetParamName(const char*);
    bool SetVar(const char*, void*, int, int);
    bool SetVar(int, void*, int, int);
    bool Draw(int);
    bool SetLocalMatrix(const MATRIX4&);
    void BeginEdit();
    void EndEdit();
    void SetUpGeoPrim(int);
};

class DrawGouraud {
public:
    COORD3* positions;
    Colour* colours;
    int count;
    DrawArray array;
    PrimitiveType primitive;
    SingleDrawPrim geo;
    EAGLInternal::ParameterSlot remaining[3];
    GeoPrimState state;
    unsigned char parameterData[16]; // Bound to "Parameters" by Init. Layout unknown.

    static void* operator new(unsigned int n) { return EAGLInternal::EAGLMalloc(n, 0); }
    DrawGouraud();
    bool Init();
    ~DrawGouraud();
    static void operator delete(void* p, unsigned int n) { EAGLInternal::EAGLFree(p, n); }
    void Begin(PrimitiveType);
    void End();
    void AddVertex(const COORD3&, const Colour&);
    void InternalFlush();
    GeoPrimState* GetState();
};

class DrawTextured {
public:
    COORD3* positions;
    Colour* colours;
    COORD2* texcoords;
    int count;
    DrawArray array;
    PrimitiveType primitive;
    SingleDrawPrim geo;
    EAGLInternal::ParameterSlot remaining[5];
    GeoPrimState state;
    unsigned char parameterData[16]; // Bound to "Parameters" by Init. Layout unknown.

    static void* operator new(unsigned int n) { return EAGLInternal::EAGLMalloc(n, 0); }
    DrawTextured();
    bool Init();
    ~DrawTextured();
    static void operator delete(void* p, unsigned int n) { EAGLInternal::EAGLFree(p, n); }
    void SetTexture(TAR*);
    void Begin(PrimitiveType);
    void End();
    void AddVertex(const COORD3&, const Colour&, const COORD2&);
    void InternalFlush();
    GeoPrimState* GetState();
    void SetModelMatrix(const MATRIX4&);
};

inline int DrawArray::FindParameter(const char* name) {
    int found = -1;
    for (int i = 0; i < parameterCount; ++i) {
        if (!strcmp(name, geoPrim->method->fieldNames[i])) {
            found = i;
            break;
        }
    }
    return found;
}
} // namespace EAGL
#endif
