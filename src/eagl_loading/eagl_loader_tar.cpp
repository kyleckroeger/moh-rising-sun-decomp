// AI-assisted GR8E69 reconstruction. See docs/research/loader-resolution.md.
#include "TARExtension.h"
#include <string.h>

using namespace EAGL;

extern Constructor oldTARConstructor __asm__("_45_GLOBAL_.N.source_system_EAGLLoader.cppkRaaaa.oldTARConstructor");
extern unsigned char failureDirectory[16464] __asm__("_45_GLOBAL_.N.source_system_EAGLLoader.cppkRaaaa.failed_shape");
extern void *EAGLResolveSymbol(const char *, bool &)
    __asm__("EAGLResolveSymbol__45_GLOBAL_.N.source_system_EAGLLoader.cppkRaaaaPCcRb");

// This 88-byte record is replaced in place by the runtime TAR.
struct StoredTAR {
    unsigned int unknown00;
    char code[4];
    unsigned char unknown08[20];
    GCClampMode u, v;
    FilterMode filter;
    unsigned char unknown28[48];
};
typedef char StoredTarSize[sizeof(StoredTAR) == sizeof(TAR) ? 1 : -1];

static const char tarPrefix[] __attribute__((section(".rodata.prefix"), aligned(4))) = "moh_tar";

static inline const SHAPE *MissingShape() {
    const unsigned char *base = failureDirectory;
    return (const SHAPE *)(base + ((const int *)base)[5]);
}

static void TARConstructor(void *, DynamicLoader *, const char *)
    __asm__("TARConstructor__45_GLOBAL_.N.source_system_EAGLLoader.cppkRaaaaPvPQ24EAGL13DynamicLoaderPCc");
static void TARConstructor(void *data, DynamicLoader *loader, const char *symbol) {
    if (strncmp(symbol, tarPrefix, 7)) {
        oldTARConstructor(data, loader, symbol);
        return;
    }

    StoredTAR *source = (StoredTAR *)data;
    StoredTAR saved = *source;
    char name[24];
    strcpy(name, "shape_");
    name[6] = source->code[0];
    name[7] = source->code[1];
    name[8] = source->code[2];
    name[9] = source->code[3];
    name[10] = 0;

    bool found;
    void *address = EAGLResolveSymbol(name, found);
    if (!found)
        address = DynamicLoader::gSymbolPool.Search(name, found);
    if (!found) {
        void *shape = 0;
        loader->GetAddr(DynamicLoader::ShapeType, name, shape);
        address = shape;
    }
    TAR *tar = (TAR *)data;
    if (address)
        new (tar) TAR((const SHAPE *)address);
    else
        new (tar) TAR(MissingShape());
    tar->GetShape();
    tar->extension.SetClampModeU(saved.u);
    tar->extension.SetClampModeV(saved.v);
    tar->SetFilterMode(saved.filter);
}
