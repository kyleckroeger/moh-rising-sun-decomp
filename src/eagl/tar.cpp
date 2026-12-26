// EAGL's textures on the GameCube: made from shapes, described by property text, and bound with their palettes. See
// docs/Rendering.md.
#include "TARExtension.h"
#include "EAGLMaterial.h"
#include "EAGLPropertyParser.h"
#include <stdlib.h>
#include <stdio.h>
#include <dolphin/gx/GXGeometry.h>

using namespace EAGL;

int TARExtension::gNumTexGens = 1;
// Nothing refers to this word, and its name is lost. EAGLInternal's failed_shape stands behind it: the picture drawn for a
// missing texture, which is artwork, so the source only declares it. The variables behind it have a section of their own.
int TARExtension::gUnknown = 4;
TexGenState TARExtension::gTexGens __attribute__((section(".data.behind_failed_shape")));
VerbosityControl TARExtension::sVerbosityControl __attribute__((section(".data.behind_failed_shape"))) = 4;

namespace EAGLInternal {
static inline int ParseTarEnum(const char *text) {
    if (strncmp(text, "EAGL::CM_", 9) == 0) {
        if (strcmp(text, "EAGL::CM_CLAMP") == 0)
            return 0;
        if (strcmp(text, "EAGL::CM_WRAP") == 0)
            return 1;
        if (strcmp(text, "EAGL::CM_MIRROR") == 0)
            return 2;
    } else if (strncmp(text, "EAGL::FM_", 9) == 0) {
        if (strcmp(text, "EAGL::FM_POINT") == 0)
            return 1;
        if (strcmp(text, "EAGL::FM_BILINEAR") == 0)
            return 2;
        if (strcmp(text, "EAGL::FM_ANISOTROPIC") == 0)
            return 3;
        if (strcmp(text, "EAGL::FM_QUINCUNX") == 0)
            return -1;
        if (strcmp(text, "EAGL::FM_GAUSSIANCUBIC") == 0)
            return -1;
    } else if (strncmp(text, "EAGL::MMM_", 10) == 0) {
        if (strcmp(text, "EAGL::MMM_OFF") == 0)
            return 0;
        if (strcmp(text, "EAGL::MMM_NEAREST") == 0)
            return 1;
        if (strcmp(text, "EAGL::MMM_LINEAR") == 0)
            return 2;
    }
    EAGL::PrintMessage(0, "INTERNAL ERROR: Invalid TAR api function parameter '%s'\n", text);
    return 0;
}
static inline bool ParseBool(const char *s) { return strcmp(s, "true") == 0; }
static inline unsigned int ParseHex(const char *s) {
    unsigned int value;
    sscanf(s, "%x", &value);
    return value;
}
static inline void HandleTarProp(EAGL::TAR &tar, const Property &p) {
    if (p.Matches("SetClampMode", 1))
        tar.SetClampMode((EAGL::ClampMode)ParseTarEnum(p.arguments[0]));
    else if (p.Matches("SetFilterMode", 1))
        tar.SetFilterMode((EAGL::FilterMode)ParseTarEnum(p.arguments[0]));
    else if (p.Matches("SetMIPMAPLODBias", 1))
        tar.SetMIPMAPLODBias(atof(p.arguments[0]));
    else if (p.Matches("SetMIPMAPMode", 1))
        tar.SetMIPMAPMode((EAGL::MIPMAPMode)ParseTarEnum(p.arguments[0]));
}
static inline EAGL::GCClampMode ParseGCEnum(const char *text) {
    if (strncmp(text, "EAGL::GCCM_", 11) == 0) {
        if (strcmp(text, "EAGL::GCCM_CLAMP") == 0)
            return EAGL::GCCM_CLAMP;
        if (strcmp(text, "EAGL::GCCM_WRAP") == 0)
            return EAGL::GCCM_WRAP;
        if (strcmp(text, "EAGL::GCCM_MIRROR") == 0)
            return EAGL::GCCM_MIRROR;
    }
    EAGL::PrintMessage(0, "INTERNAL ERROR: Invalid TAR value %s\n", text);
    return EAGL::GCCM_CLAMP;
}
void *RuntimeAllocTARConstructor(const char *source, EAGL::DynamicLoader *loader, int &arrayCount, bool &uid,
                                 const char *) {
    PropertyParser parser(source);
    int count = 1;
    EAGL::TAR *tar = 0;
    for (int i = 0; i < parser.GetCount(); ++i) {
        const Property &p = parser.GetProperty(i);
        if (p.Matches("UID"))
            uid = true;
        else if (p.Matches("SHAPENAME")) {
            if (!tar) {
                const char *name = p.arguments[0];
                count = atoi(p.arguments[1]);
                char symbol[12] = "shape_\0\0\0\0\0";
                symbol[6] = name[0];
                symbol[7] = name[1];
                symbol[8] = name[2];
                symbol[9] = name[3];
                symbol[10] = 0;
                bool found;
                const SHAPE *shape = (const SHAPE *)EAGL::DynamicLoader::gSymbolPool.Search(symbol, found);
                if (!found) {
                    void *address;
                    loader->GetAddr(EAGL::DynamicLoader::ShapeType, symbol, address);
                    shape = (const SHAPE *)address;
                }
                if (!shape)
                    shape = (const SHAPE *)(GetFailedShape());
                tar = (EAGL::TAR *)EAGLMalloc(count * ((sizeof(EAGL::TAR) + 31) & ~31), 0);
                new (tar) EAGL::TAR(shape);
                tar->GetShape();
            }
        } else if (tar) {
            if (p.Matches("CLUTNAME", 1)) {
                const char *name = p.arguments[0];
                const SHAPE *shape = 0;
                char symbol[12] = "shape_\0\0\0\0\0";
                symbol[6] = name[0];
                symbol[7] = name[1];
                symbol[8] = name[2];
                symbol[9] = name[3];
                symbol[10] = 0;
                bool found;
                shape = (const SHAPE *)EAGL::DynamicLoader::gSymbolPool.Search(symbol, found);
                if (!found) {
                    void *address;
                    shape = 0;
                    loader->GetAddr(EAGL::DynamicLoader::ShapeType, symbol, address);
                }
                if (shape) {
                    unsigned char format = *(const unsigned char *)shape;
                    if (format < 48 || format > 50)
                        shape = SHAPE_clut(shape);
                    if (shape)
                        tar->SwapClut(shape);
                }
            } else if (p.StartsWith("GCEXTOBJ")) {
                if (p.Matches("GCEXTOBJ_SetLODBiasClamp", 1))
                    tar->extension.SetLODBiasClamp(ParseBool(p.arguments[0]));
                else if (p.Matches("GCEXTOBJ_SetClampModeU", 1))
                    tar->extension.SetClampModeU(ParseGCEnum(p.arguments[0]));
                else if (p.Matches("GCEXTOBJ_SetClampModeV", 1))
                    tar->extension.SetClampModeV(ParseGCEnum(p.arguments[0]));
            } else
                HandleTarProp(*tar, p);
        }
    }
    for (int i = 1; i < count; ++i)
        new ((void *)((char *)tar + i * ((sizeof(EAGL::TAR) + 31) & ~31))) EAGL::TAR(*tar);
    arrayCount = count;
    return tar;
}

struct RuntimeTAR {
    EAGL::TAR tar;
    unsigned char unknown58[8];
};

void RuntimeAllocTARDestructor(void *data, int count) {
    RuntimeTAR *items = (RuntimeTAR *)data;
    for (int i = 0; i < count; ++i)
        items[i].tar.~TAR();
    EAGLFree(data, sizeof(RuntimeTAR) * count);
}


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

void TARDestructor(void *data) {
    ((EAGL::TAR *)data)->~TAR();
}
}

TAR::TAR() {}

TAR::TAR(const SHAPE *shape) {
    if ((ShapeHeader(shape).width & (ShapeHeader(shape).width - 1)) ||
        (ShapeHeader(shape).height & (ShapeHeader(shape).height - 1)))
        extension.clampV = extension.clampU = GX_CLAMP;
    else
        extension.clampV = extension.clampU = GX_REPEAT;
    extension.InitFromShape(shape);
}

TAR::TAR(const TAR &other) { extension = other.extension; }

TAR::~TAR() {}

void TAR::Use() { extension.Use(GX_TEXMAP0, 0); }

const SHAPE *TAR::GetShape() const { return extension.shape; }

bool TAR::SetClampMode(ClampMode mode) {
    if (((ShapeHeader(extension.shape).width & (ShapeHeader(extension.shape).width - 1)) ||
         (ShapeHeader(extension.shape).height & (ShapeHeader(extension.shape).height - 1))) &&
        mode != 0)
        mode = CM_CLAMP;
    extension.clampU = extension.clampV = (GXTexWrapMode)mode;
    GXInitTexObjWrapMode(&extension.texture, extension.clampU, extension.clampV);
    return true;
}

void TARExtension::SetClampModeU(GCClampMode mode) {
    int size = ShapeHeader(shape).width;
    if ((size & (size - 1)) && mode != 0)
        mode = GCCM_CLAMP;
    clampU = (GXTexWrapMode)mode;
    GXInitTexObjWrapMode(&texture, clampU, clampV);
}

void TARExtension::SetClampModeV(GCClampMode mode) {
    int size = ShapeHeader(shape).height;
    if ((size & (size - 1)) && mode != 0)
        mode = GCCM_CLAMP;
    clampV = (GXTexWrapMode)mode;
    GXInitTexObjWrapMode(&texture, clampU, clampV);
}

int TARExtension::InitFromShape(const SHAPE *input) {
    if (input)
        shape = input;
    else
        shape = EAGLInternal::GetFailedShape();
    numMipmaps = ((ShapeHeader(shape).flags >> 12) & 15) + 1;
    if (numMipmaps > 1 && ((ShapeHeader(shape).width & (ShapeHeader(shape).width - 1)) ||
                           (ShapeHeader(shape).height & (ShapeHeader(shape).height - 1))))
        numMipmaps = 1;
    usesPalette = false;
    switch ((unsigned int)ShapeHeader(shape).format) {
    case 16:
        format = GX_TF_I4;
        break;
    case 17:
        format = GX_TF_I8;
        break;
    case 18:
        format = GX_TF_IA4;
        break;
    case 19:
        format = GX_TF_IA8;
        break;
    case 20:
        format = GX_TF_RGB565;
        break;
    case 21:
        format = GX_TF_RGB5A3;
        break;
    case 22:
        format = GX_TF_RGBA8;
        break;
    case 24:
        format = (GXTexFmt)GX_TF_C4;
        usesPalette = true;
        break;
    case 25:
        format = (GXTexFmt)GX_TF_C8;
        usesPalette = true;
        break;
    case 26:
        format = (GXTexFmt)GX_TF_C14X2;
        usesPalette = true;
        break;
    case 30:
        format = GX_TF_CMPR;
        break;
    default:
        format = GX_TF_CMPR;
        break;
    }
    if (usesPalette) {
        if (!SetClut(SHAPE_clut(shape))) {
            PrintMessage(0, "EAGL::TARExtension::InitFromShape - Invalid CLUT type in shape");
            return 0;
        }
        GXInitTexObjCI(&texture, (void *)ShapePixels(shape), ShapeHeader(shape).width,
                       ShapeHeader(shape).height, (GXCITexFmt)format, clampU, clampV, GX_FALSE, 0);
    } else
        GXInitTexObj(&texture, (void *)ShapePixels(shape), ShapeHeader(shape).width,
                     ShapeHeader(shape).height, format, clampU, clampV, GX_FALSE);
    return 1;
}

void TARExtension::SetTextureLODStates() {
    Device::Get()->GetCurrentRenderContext();
    int maxLOD = numMipmaps - 1;
    GXTexFilter minFilter = GX_LINEAR;
    if (maxLOD != 0)
        minFilter = GX_LIN_MIP_NEAR;
    MipMapModeOverride mipmapOverride;
    RenderContextExtensionBase::GetMipMapModeOverride(mipmapOverride);
    int mode = mipmapOverride == -1 ? mipmapMode : mipmapOverride;
    switch (mode) {
    case 0:
        maxLOD = 0;
        break;
    case 2:
        if (!usesPalette) {
            minFilter = GX_LINEAR;
            if (maxLOD != 0)
                minFilter = GX_LIN_MIP_LIN;
        }
        break;
    }
    FilterModeOverride filterOverride;
    RenderContextExtensionBase::GetFilterModeOverride(filterOverride);
    float biasOverride;
    RenderContextExtensionBase::GetMipmapLODBiasOverride(biasOverride);
    FilterMode filter = filterMode;
    float bias = lodBias;
    switch (filterOverride) {
    case 1:
        filter = FM_POINT;
        break;
    case 2:
        filter = FM_BILINEAR;
        break;
    case 3:
        filter = FM_ANISOTROPIC;
        break;
    }
    if (biasOverride != 0.0f)
        bias = biasOverride;
    GXAnisotropy anisotropy = GX_ANISO_4;
    AnisotropyOverride anisotropyOverride;
    RenderContextExtensionBase::GetMaxAnisotropyOverride(anisotropyOverride);
    switch (anisotropyOverride) {
    case 0:
        anisotropy = GX_ANISO_1;
        break;
    case 1:
        anisotropy = GX_ANISO_2;
        break;
    case 2:
        anisotropy = GX_ANISO_4;
        break;
    }
    switch (filter) {
    case FM_POINT:
        GXInitTexObjLOD(&texture, GX_NEAR, GX_NEAR, 0.0f, 0.0f, bias, lodBiasClamp, GX_FALSE, GX_ANISO_1);
        break;
    case FM_BILINEAR:
        GXInitTexObjLOD(&texture, minFilter, GX_LINEAR, 0.0f, maxLOD, bias, lodBiasClamp, GX_FALSE,
                        GX_ANISO_1);
        break;
    case FM_ANISOTROPIC:
        GXInitTexObjLOD(&texture, minFilter, GX_LINEAR, 0.0f, maxLOD, bias, lodBiasClamp, GX_FALSE,
                        anisotropy);
        break;
    }
}

void TARExtension::Use(GXTexMapID unit, unsigned int paletteId) {
    SetTextureLODStates();
    if (usesPalette) {
        GXLoadTlut(&palette, paletteId);
        GXInitTexObjTlut(&texture, paletteId);
    }
    GXLoadTexObj(&texture, unit);
    const SHAPE *clut = SHAPE_clut(shape);
    if (clut && ShapeHeader(clut).format == 51) {
        GXTlutObj second;
        const void *pixels = ShapePixels(clut);
        unsigned short count = ShapeHeader(clut).width;
        void *data = (void *)(((unsigned int)pixels + ((unsigned int)count << 1) + 31) & ~31);
        GXInitTlutObj(&second, data, GX_TL_IA8, count);
        GXLoadTlut(&second, ++paletteId);
        GXInitTexObjTlut(&texture, paletteId);
        GXLoadTexObj(&texture, (GXTexMapID)(unit + 1));
    }
}

void TARExtension::SetLODBiasClamp(bool value) { lodBiasClamp = value; }

bool TAR::SetFilterMode(FilterMode mode) {
    if (mode != -1) {
        extension.filterMode = mode;
        return true;
    }
    return false;
}

bool TAR::SetMIPMAPLODBias(float value) {
    bool okay = true;
    if (value > 3.99f) {
        value = 3.99f;
        okay = false;
    } else if (value < -4.0f) {
        value = -4.0f;
        okay = false;
    }
    extension.lodBias = value;
    return okay;
}

bool TAR::SetMIPMAPMode(MIPMAPMode mode) {
    extension.mipmapMode = mode;
    return true;
}

bool TAR::SwapClut(const SHAPE *shape) { return extension.SetClut(shape); }

bool TAR::SwapShape(const SHAPE *shape) {
    if (!extension.InitFromShape(shape))
        return false;
    return true;
}

bool TARExtension::SetClut(const SHAPE *clut) {
    if (usesPalette && clut) {
        GXTlutFmt format;
        switch ((unsigned int)ShapeHeader(clut).format) {
        case 49:
            format = GX_TL_RGB565;
            break;
        case 50:
            format = GX_TL_RGB5A3;
            break;
        case 51:
            format = GX_TL_IA8;
            break;
        case 48:
        default:
            format = GX_TL_IA8;
            break;
        }
        unsigned short count = ShapeHeader(clut).width;
        void *pixels = (void *)ShapePixels(clut);
        GXInitTlutObj(&palette, pixels, format, count);
        return true;
    }
    return false;
}

void TARExtension::SetNumTexGens(int n) {
    gNumTexGens = n;
    GXSetNumTexGens(n);
}
void TARExtension::SetTexCoordGen(GXTexCoordID id, GXTexGenType type, GXTexGenSrc source, unsigned int matrix, unsigned char normalize, unsigned int postMatrix) {
    gTexGens.type[id] = type;
    gTexGens.source[id] = source;
    gTexGens.matrix[id] = matrix;
    gTexGens.normalize[id] = normalize;
    gTexGens.postMatrix[id] = postMatrix;
    GXSetTexCoordGen2(id, gTexGens.type[id], gTexGens.source[id], gTexGens.matrix[id], gTexGens.normalize[id], gTexGens.postMatrix[id]);
}
void TARExtension::ResetTexCoordGens() {
    for (int i = 0; i < 8; ++i) {
        gTexGens.type[i] = GX_TG_MTX2x4;
        gTexGens.source[i] = (GXTexGenSrc)(i + GX_TG_TEX0);
        gTexGens.matrix[i] = GX_IDENTITY;
        gTexGens.normalize[i] = 0;
        gTexGens.postMatrix[i] = GX_PTIDENTITY;
    }
}

TARExtension::TARExtension() {
    shape = 0;
    numMipmaps = 0;
    filterMode = FM_BILINEAR;
    mipmapMode = MMM_LINEAR;
    lodBias = 0.0f;
    clampU = GX_REPEAT;
    clampV = GX_REPEAT;
    lodBiasClamp = 0;
    usesPalette = false;
}

TARExtension::~TARExtension() {}
