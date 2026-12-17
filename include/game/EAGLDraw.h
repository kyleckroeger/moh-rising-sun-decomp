#ifndef GAME_EAGL_DRAW_H
#define GAME_EAGL_DRAW_H
#include "EAGLMaterial.h"

// Buffer views follow the original access widths. See docs/Rendering.md.
struct COORD2 { float x, y; };

namespace EAGL {
class DynamicModel {
public:
    unsigned char unknown[88]; // DynamicModel allocation in DrawArray::DrawArray.
    DynamicModel();
    ~DynamicModel();
    static void* operator new(unsigned int n) { return EAGLInternal::EAGLMalloc(n, 0); }
    void AddGeoPrim(GeoPrim*);
    void Draw();
    void SetModelMatrix(const MATRIX4&);
};

class GeoPrim {
public:
    RenderMethod* method;
    int unknown_04;
    EAGLInternal::ParameterSlot parameters[1]; // Variable-length tail.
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
    int unknown_34;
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
    unsigned char unknown_4c[48];
    GeoPrimState state;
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
    unsigned char unknown_50[64];
    GeoPrimState state;
    void Begin(PrimitiveType);
    void End();
    void AddVertex(const COORD3&, const Colour&, const COORD2&);
    void InternalFlush();
    GeoPrimState* GetState();
    void SetModelMatrix(const MATRIX4&);
};
} // namespace EAGL
#endif
