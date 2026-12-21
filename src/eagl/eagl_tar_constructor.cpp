// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#ifdef DECOMP_COMPARE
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

static inline const SHAPE *FindShape(DynamicLoader *loader, const char *name) {
    bool found;
    const SHAPE *shape = (const SHAPE *)DynamicLoader::gSymbolPool.Search(name, found);
    if (!found) {
        void *address = 0;
        loader->GetAddr(DynamicLoader::ShapeType, name, address);
        shape = (const SHAPE *)address;
    }
    return shape;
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
    const SHAPE *shape = FindShape(loader, name);
    TAR *tar;
    if (shape)
        tar = new (data) TAR(shape);
    else {
        PrintMessage(11, "Shape %4.4s not found. Using dummy texture!\n", saved.code);
        tar = new (data) TAR(GetFailedShape());
    }
    SetWrap(tar, saved);

    if (saved.hasClut) {
        sprintf(clutName, "shape_%.4s", saved.clutCode);
        const SHAPE *palette = FindShape(loader, clutName);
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
#endif
