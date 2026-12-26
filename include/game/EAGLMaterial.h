#ifndef GAME_EAGL_MATERIAL_H
#define GAME_EAGL_MATERIAL_H
#include "EAGLTransform.h"
#include "EAGLGeoPrimState.h"
#include "TARExtension.h"
#include "TevStage.h"
#include "EAGLRenderContext.h"
#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXLighting.h>
#include <dolphin/gx/GXTransform.h>
#include <dolphin/gx/GXDispList.h>
#include <dolphin/os/OSCache.h>
namespace EAGL {
class GeoPrim;
class DeviceExtension {
public:
    Device *owner;
    static VerbosityControl sVerbosityControl;
    DeviceExtension(Device *);
    ~DeviceExtension();
    // Old functions that the linker dropped. Only their names are known.
    void NewTextureRenderContext();
    void DeleteTextureRenderContext();
};

class Device {
public:
    DeviceExtension extension;
    EAGLInternal::DevicePrivate privateData; // +4
    void AddRenderContext(RenderContextBase *);
    void RemoveRenderContext(RenderContextBase *);
    static void operator delete(void *p, unsigned int size) { EAGLInternal::EAGLFree(p, size); }
    Device();
    ~Device();
    int Init();
    RenderContext *NewRenderContext();
    void *operator new(unsigned int n) { return EAGLInternal::EAGLMalloc(n, 0); }
    // Inferred: Screen.cpp's label stands in its pool, but the allocator is given no name.
    void *operator new(unsigned int n, const char *) { return EAGLInternal::EAGLMalloc(n, 0); }
    static Device* Get();
    static void SetNewOverride(void *(*)(unsigned int, const char *));
    static void SetDeleteOverride(void (*)(void *, unsigned int));
    void DeleteRenderContext(RenderContext *);
    RenderContext* GetCurrentRenderContext() const;
    RenderContextBase* GetCurrentContext() const;
    static void *gGameLink; // Never used. The type is unknown.
    static VerbosityControl sVerbosityControl;
};

// The constructor prepends one 20-byte registration to the global method list.
class RenderMethod {
public:
    typedef void (*Draw)(GeoPrim*);
    Draw draw;
    char** fieldNames;
    int* fieldSizes;
    char* name;
    RenderMethod* next;

    RenderMethod(Draw, char**, int*, char*);
    static void (*gCleanUpFunction)();
    static unsigned int gUnknown[9]; // Zero and never used.
    static unsigned char* gVertexArrays[26];
    static unsigned char gVertexStrides[26];
    static void IncrementArray(GXAttr, int);
    static void IncrementArrays(int);
    static void SetArray(GXAttr,void*,unsigned char);
    // Stand-ins, see rendermethod.cpp.
    static void InsertUserDraw();
    static void SetVolatileBufferSize();
    static void GetVolatileBufferHighWaterMark();
    static void ResetVolatileBufferHighWaterMark();
    static void GetCurrentVolatileBuffer();
    static void StartDataStuffing();
    static void StuffData();
    static void StopDataStuffing();
    static void UnknownProfile();
};
}
static inline GXColor WhiteColour() {
    GXColor c={255};
    c.g=255;
    c.b=255;
    c.a=255;
    return c;
}
namespace EAGLInternal {
extern EAGL::RenderMethod *gpRenderMethodList;
struct ParameterSlot {
    unsigned int elementCount;
    void* value;
};
// Descriptive storage fields. Twenty Render callers reserve 192 bytes for this
// record; ProcessPCode initializes the remaining execution state. Unknown words
// retain explicit byte storage. Do not infer the original constructor or names.
struct PCodeData {
    ParameterSlot* parameters;
    unsigned char* variationCode;
    unsigned int* identifier;
    int block;
    void** volatileData;
    void** lastVolatileSource;
    int numVolatiles;
    int* noUploadsConstantSize;
    int* noUploadsVariableSize;
    unsigned char* defaultPCode;
    void* displayList;
    unsigned int displayListSize;
    bool textureDirty[8];
    union {
        int index8[24]; // GX vertex attributes, selected by PCode opcode 8.
        struct {
            unsigned char unknown_50[0x28];
            int positionIndex8;
            int normalIndex8;
            unsigned char unknown_80[8];
            int colourIndex8;
            unsigned char unknown_8c[4];
            int textureIndex8[8];
        };
    };
    bool resetState;
    bool formatDirty;
    bool fastDisplayList;
    bool drawArrays;
};
// Original per-material static objects are 116 bytes. Unused fields stay unknown.
struct StaticData {
    int attributesPerVertex;
    EAGL::GeoPrimState* state;
    unsigned int vertexFormat;
    unsigned char unknown_0c[0x28];
    int positionIndex8;
    int normalIndex8;
    unsigned char unknown_3c[8];
    int colourIndex8;
    unsigned char unknown_48[4];
    int textureIndex8[8];
    unsigned int preserveVertexFormat;
    unsigned int vertexColours;
};
}
namespace EAGLInternal {
extern int CurrentVariation;
void ProcessPCode(PCodeData&,EAGL::GeoPrim*,int);
}
extern unsigned char* gpDisplayList;
extern int gDisplayListSize;
static inline EAGL::RenderContextExtensionBase* ContextExtension(EAGL::RenderContext* context) {
    return (EAGL::RenderContextExtensionBase*)((unsigned char*)context+0x10);
}
// GX hardware FIFO aliases for its byte, halfword and word ports.
union FifoPort { unsigned char byte; unsigned short half; unsigned int word; };
// Native SN hardware-address declaration; allocates no executable RAM.
volatile FifoPort GXWGFifo __attribute__((address(0xcc008000)));
#define FIFO8 GXWGFifo.byte
#define FIFO16 GXWGFifo.half
#define FIFO32 GXWGFifo.word
static inline void CallList(const void* list, unsigned int bytes, bool fast) {
    if (fast) {FIFO8=0x40;FIFO32=(unsigned int)list;FIFO32=bytes;}
    else GXCallDisplayList((void*)list,bytes);
}
#endif
