// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#include "TARExtension.h"
#include <stdio.h>

namespace EAGLInternal {
using namespace EAGL;

struct StoredTAR {
    unsigned int unknown00;
    char code[4];
    unsigned char unknown08[20];
    int wrapU, wrapV;
    unsigned int unknown24;
    int hasClut;
    char clutCode[4];
    unsigned char unknown30[40];
};
typedef char StoredTarSize[sizeof(StoredTAR) == sizeof(TAR) ? 1 : -1];

// Inferred helpers. The shape comes back through a reference, as the original keeps it
// in the caller's variable from the search on.
static inline void *GetAddress(DynamicLoader *loader, const char *name) {
    void *address = 0;
    loader->GetAddr(DynamicLoader::ShapeType, name, address);
    return address;
}

static inline void FindShape(const SHAPE *&shape, DynamicLoader *loader, const char *name) {
    bool found;
    shape = (const SHAPE *)DynamicLoader::gSymbolPool.Search(name, found);
    if (!found)
        shape = (const SHAPE *)GetAddress(loader, name);
}

static inline void SetWrap(TAR *tar, const StoredTAR &info) {
    if (!info.wrapU)
        tar->extension.SetClampModeU(GCCM_CLAMP);
    else
        tar->extension.SetClampModeU(GCCM_WRAP);
    if (!info.wrapV)
        tar->extension.SetClampModeV(GCCM_CLAMP);
    else
        tar->extension.SetClampModeV(GCCM_WRAP);
}

void TARConstructor(void *data, DynamicLoader *loader, const char *) {
    StoredTAR *source = (StoredTAR *)data;
    StoredTAR saved = *source;
    char name[24], clutName[24];
    sprintf(name, "shape_%.4s", source->code);
    const SHAPE *shape;
    FindShape(shape, loader, name);
    TAR *tar;
    if (shape) {
        tar = (TAR *)source;
        new (tar) TAR(shape);
    } else {
        PrintMessage(11, "Shape %4.4s not found. Using dummy texture!\n", saved.code);
        tar = (TAR *)source;
        new (tar) TAR(GetFailedShape());
    }
    SetWrap(tar, saved);

    if (saved.hasClut) {
        sprintf(clutName, "shape_%.4s", saved.clutCode);
        const SHAPE *palette;
        FindShape(palette, loader, clutName);
        if (palette) {
            unsigned char format = ShapeHeader(palette).format;
            if (format < '0' || format > '2')
                palette = SHAPE_clut(palette);
        }
        if (palette)
            tar->SwapClut(palette);
    }
}
} // namespace EAGLInternal
