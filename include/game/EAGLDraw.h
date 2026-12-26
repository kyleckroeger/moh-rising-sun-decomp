#ifndef GAME_EAGL_DRAW_H
#define GAME_EAGL_DRAW_H
#include "EAGLMaterial.h"
extern "C" int strcmp(const char*, const char*);

// Buffer views follow the original access widths. See docs/Rendering.md.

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
    // Stand-ins: the strings and constants of dropped functions in model.cpp.
    static void UnknownIdentity(float*);
    static const char* UnknownDisplayList();
    static const char* UnknownDrawName();
    static float UnknownUnsigned(unsigned int);
    static float UnknownSigned(int);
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

} // namespace EAGL

// The primitives of the two single-draw methods, with one slot per field after "Parameters" in the base class. The class
// names are original, and so is the size of 48 bytes: the draw context has a static GeoPrim_SingleDrawGouraud.
class GeoPrim_SingleDrawGouraud : public EAGL::GeoPrim {
public:
    EAGLInternal::ParameterSlot modelViewMatrix, coordinates, colours, state;
    static int gNumVolatiles;
    static unsigned char gDefaultPCode[9];
    static unsigned int gIdentifier;
    static void* gLastVolatileSource[2];
    static void* gVolatileData[2];
    static int gNoUploadsConstantSize;
    static int gNoUploadsVariableSize;
    GeoPrim_SingleDrawGouraud(); // Inline in EAGLDrawObject.h.
    static void* operator new(unsigned int, void* p) { return p; }
};
class GeoPrim_SingleDrawTexture : public EAGL::GeoPrim {
public:
    EAGLInternal::ParameterSlot modelViewMatrix, coordinates, colours, uv, texture, state;
    static int gNumVolatiles;
    static unsigned char gDefaultPCode[13];
    static unsigned int gIdentifier;
    static void* gLastVolatileSource[3];
    static void* gVolatileData[3];
    static int gNoUploadsConstantSize;
    static int gNoUploadsVariableSize;
    GeoPrim_SingleDrawTexture(); // Inline in EAGLDrawObject.h.
    static void* operator new(unsigned int, void* p) { return p; }
};

namespace EAGL {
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
    // Placement only: the draw context rebuilds its static array in place.
    static void *operator new(unsigned int, void *p) { return p; }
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
    GeoPrim_SingleDrawGouraud geo;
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
    GeoPrim_SingleDrawTexture geo;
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
