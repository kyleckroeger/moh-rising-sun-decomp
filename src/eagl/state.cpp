// EAGL's primitive state on the GameCube: blending, depth, culling and vertex formats. See docs/Rendering.md.
#include "EAGLGeoPrimState.h"
#include "EAGLMaterial.h"
#include "EAGLStateProperties.h"

namespace EAGL {
class DynamicLoader;

bool GeoPrimStateExtension::gStateInitialized = false;
// This word and the four after the vertex type stand between the others in the original. Nothing refers to them, and their names are lost.
int GeoPrimStateExtension::gUnknown1 = 0;
bool GeoPrimStateExtension::gCullClockwise = false;
bool GeoPrimStateExtension::gZWritesEnable = true;
bool GeoPrimStateExtension::gColourWritesEnable = true;
unsigned int GeoPrimStateExtension::gVertexFormat = 0;
unsigned int GeoPrimStateExtension::gVertexDataType = 0;
int GeoPrimStateExtension::gUnknown2 = 4;
VerbosityControl GeoPrimStateExtension::sVerbosityControl __attribute__((section(".data"))) = 4;
GeoPrimStateValues GeoPrimStateExtension::gCurrentState __attribute__((section(".data"), aligned(8)));
}

namespace EAGLInternal {
void *RuntimeAllocGeoPrimStateConstructor(const char *source, EAGL::DynamicLoader *, int &, bool &uid,
                                          const char *) {
    PropertyParser parser(source);
    EAGL::GeoPrimState *state = new EAGL::GeoPrimState;
    for (int i = 0; i < parser.GetCount(); ++i) {
        const Property &p = parser.GetProperty(i);
        if (p.Matches("UID"))
            uid = true;
        else if (p.StartsWith("GCEXTOBJ")) {
            if (p.Matches("GCEXTOBJ_SetZWritesEnable", 1))
                state->extension.SetZWritesEnable(ParseBool(p.arguments[0]));
            else if (p.Matches("GCEXTOBJ_SetCullDirection", 1))
                state->extension.SetCullDirection(
                    (EAGL::CullDirection)StringToCommonStateEnum(p.arguments[0]));
            else if (p.Matches("GCEXTOBJ_SetBlendMode", 4)) {
                const PropertyArgument *args = p.arguments;
                GXBlendMode mode = (GXBlendMode)StringToPlatformStateEnum(args[0]);
                GXBlendFactor source = (GXBlendFactor)StringToPlatformStateEnum(args[1]);
                GXBlendFactor dest = (GXBlendFactor)StringToPlatformStateEnum(args[2]);
                GXLogicOp op = (GXLogicOp)StringToPlatformStateEnum(args[3]);
                state->extension.SetBlendMode(mode, source, dest, op);
            } else if (p.Matches("GCEXTOBJ_SetCurrentVertex", 2)) {
                const PropertyArgument *args = p.arguments;
                int format = atoi(args[1]);
                int type = atoi(args[2]);
                state->extension.SetCurrentVertex(format, type);
            } else if (p.Matches("GCEXTOBJ_SetAttributeFormat", 4)) {
                const PropertyArgument *args = p.arguments;
                int format = atoi(args[0]);
                GXAttr attr = (GXAttr)StringToPlatformStateEnum(args[1]);
                GXCompCnt count = (GXCompCnt)StringToPlatformStateEnum(args[2]);
                GXCompType type = (GXCompType)StringToPlatformStateEnum(args[3]);
                unsigned char fraction = atoi(args[0]);
                state->extension.SetAttributeFormat(format, attr, count, type, fraction);
            }
        } else
            HandleDefaultStateProp(*state, p);
    }
    return state;
}

void RuntimeAllocGeoPrimStateDestructor(void *p, int) { delete (EAGL::GeoPrimState *)p; }

int StringToPlatformStateEnum(const char *text) {
    if (strncmp(text, "EAGL::GCBM_", 11) == 0) {
        if (strcmp(text, "EAGL::GCBM_NONE") == 0)
            return 0;
        if (strcmp(text, "EAGL::GCBM_BLEND") == 0)
            return 1;
        if (strcmp(text, "EAGL::GCBM_LOGIC") == 0)
            return 2;
        if (strcmp(text, "EAGL::GCBM_SUBTRACT") == 0)
            return 3;
        if (strcmp(text, "EAGL::GCBM_MAX") == 0)
            return 4;
    } else if (strncmp(text, "EAGL::GCBL_", 11) == 0) {
        if (strcmp(text, "EAGL::GCBL_ZERO") == 0)
            return 0;
        if (strcmp(text, "EAGL::GCBL_ONE") == 0)
            return 1;
        if (strcmp(text, "EAGL::GCBL_SRCCLR") == 0)
            return 2;
        if (strcmp(text, "EAGL::GCBL_INVSRCCLR") == 0)
            return 3;
        if (strcmp(text, "EAGL::GCBL_SRCALPHA") == 0)
            return 4;
        if (strcmp(text, "EAGL::GCBL_INVSRCALPHA") == 0)
            return 5;
        if (strcmp(text, "EAGL::GCBL_DSTALPHA") == 0)
            return 6;
        if (strcmp(text, "EAGL::GCBL_INVDSTALPHA") == 0)
            return 7;
        if (strcmp(text, "EAGL::GCBL_DSTCLR") == 0)
            return 2;
        if (strcmp(text, "EAGL::GCBL_INVDSTCLR") == 0)
            return 3;
    } else if (strncmp(text, "EAGL::GCLO_", 11) == 0) {
        if (strcmp(text, "EAGL::GCLO_CLEAR") == 0)
            return 0;
        if (strcmp(text, "EAGL::GCLO_AND") == 0)
            return 1;
        if (strcmp(text, "EAGL::GCLO_REVAND") == 0)
            return 2;
        if (strcmp(text, "EAGL::GCLO_COPY") == 0)
            return 3;
        if (strcmp(text, "EAGL::GCLO_INVAND") == 0)
            return 4;
        if (strcmp(text, "EAGL::GCLO_NOOP") == 0)
            return 5;
        if (strcmp(text, "EAGL::GCLO_XOR") == 0)
            return 6;
        if (strcmp(text, "EAGL::GCLO_OR") == 0)
            return 7;
        if (strcmp(text, "EAGL::GCLO_NOR") == 0)
            return 8;
        if (strcmp(text, "EAGL::GCLO_EQUIV") == 0)
            return 9;
        if (strcmp(text, "EAGL::GCLO_INV") == 0)
            return 10;
        if (strcmp(text, "EAGL::GCLO_REVOR") == 0)
            return 11;
        if (strcmp(text, "EAGL::GCLO_INVCOPY") == 0)
            return 12;
        if (strcmp(text, "EAGL::GCLO_INVOR") == 0)
            return 13;
        if (strcmp(text, "EAGL::GCLO_NAND") == 0)
            return 14;
        if (strcmp(text, "EAGL::GCLO_SET") == 0)
            return 15;
    } else if (strncmp(text, "EAGL::GCA_", 10) == 0) {
        if (strcmp(text, "EAGL::GCA_VA_PNMTXIDX") == 0)
            return 0;
        if (strcmp(text, "EAGL::GCA_VA_TEX0MTXIDX") == 0)
            return 1;
        if (strcmp(text, "EAGL::GCA_VA_TEX1MTXIDX") == 0)
            return 2;
        if (strcmp(text, "EAGL::GCA_VA_TEX2MTXIDX") == 0)
            return 3;
        if (strcmp(text, "EAGL::GCA_VA_TEX3MTXIDX") == 0)
            return 4;
        if (strcmp(text, "EAGL::GCA_VA_TEX4MTXIDX") == 0)
            return 5;
        if (strcmp(text, "EAGL::GCA_VA_TEX5MTXIDX") == 0)
            return 6;
        if (strcmp(text, "EAGL::GCA_VA_TEX6MTXIDX") == 0)
            return 7;
        if (strcmp(text, "EAGL::GCA_VA_TEX7MTXIDX") == 0)
            return 8;
        if (strcmp(text, "EAGL::GCA_VA_POS") == 0)
            return 9;
        if (strcmp(text, "EAGL::GCA_VA_NRM") == 0)
            return 10;
        if (strcmp(text, "EAGL::GCA_VA_CLR0") == 0)
            return 11;
        if (strcmp(text, "EAGL::GCA_VA_CLR1") == 0)
            return 12;
        if (strcmp(text, "EAGL::GCA_VA_TEX0") == 0)
            return 13;
        if (strcmp(text, "EAGL::GCA_VA_TEX1") == 0)
            return 14;
        if (strcmp(text, "EAGL::GCA_VA_TEX2") == 0)
            return 15;
        if (strcmp(text, "EAGL::GCA_VA_TEX3") == 0)
            return 16;
        if (strcmp(text, "EAGL::GCA_VA_TEX4") == 0)
            return 17;
        if (strcmp(text, "EAGL::GCA_VA_TEX5") == 0)
            return 18;
        if (strcmp(text, "EAGL::GCA_VA_TEX6") == 0)
            return 19;
        if (strcmp(text, "EAGL::GCA_VA_TEX7") == 0)
            return 20;
        if (strcmp(text, "EAGL::GCA_VA_POS_MTX_ARRAY") == 0)
            return 21;
        if (strcmp(text, "EAGL::GCA_VA_NRM_MTX_ARRAY") == 0)
            return 22;
        if (strcmp(text, "EAGL::GCA_VA_TEX_MTX_ARRAY") == 0)
            return 23;
        if (strcmp(text, "EAGL::GCA_VA_LIGHT_ARRAY") == 0)
            return 24;
        if (strcmp(text, "EAGL::GCA_VA_NBT") == 0)
            return 25;
        if (strcmp(text, "EAGL::GCA_VA_MAX_ATTR") == 0)
            return 26;
        if (strcmp(text, "EAGL::GCA_VA_NULL") == 0)
            return 255;
    } else if (strncmp(text, "EAGL::GCCC_", 11) == 0) {
        if (strcmp(text, "EAGL::GCCC_POS_XY") == 0)
            return 0;
        if (strcmp(text, "EAGL::GCCC_POS_XYZ") == 0)
            return 1;
        if (strcmp(text, "EAGL::GCCC_NRM_XYZ") == 0)
            return 0;
        if (strcmp(text, "EAGL::GCCC_NRM_NBT") == 0)
            return 1;
        if (strcmp(text, "EAGL::GCCC_NRM_NBT3") == 0)
            return 2;
        if (strcmp(text, "EAGL::GCCC_CLR_RGB") == 0)
            return 0;
        if (strcmp(text, "EAGL::GCCC_CLR_RGBA") == 0)
            return 1;
        if (strcmp(text, "EAGL::GCCC_TEX_S") == 0)
            return 0;
        if (strcmp(text, "EAGL::GCCC_TEX_ST") == 0)
            return 1;
    } else if (strncmp(text, "EAGL::GCCT_", 11) == 0) {
        if (strcmp(text, "EAGL::GCCT_U8") == 0)
            return 0;
        if (strcmp(text, "EAGL::GCCT_S8") == 0)
            return 1;
        if (strcmp(text, "EAGL::GCCT_U16") == 0)
            return 2;
        if (strcmp(text, "EAGL::GCCT_S16") == 0)
            return 3;
        if (strcmp(text, "EAGL::GCCT_F32") == 0)
            return 4;
        if (strcmp(text, "EAGL::GCCT_RGB565") == 0)
            return 0;
        if (strcmp(text, "EAGL::GCCT_RGB8") == 0)
            return 1;
        if (strcmp(text, "EAGL::GCCT_RGBX8") == 0)
            return 2;
        if (strcmp(text, "EAGL::GCCT_RGBA4") == 0)
            return 3;
        if (strcmp(text, "EAGL::GCCT_RGBA6") == 0)
            return 4;
        if (strcmp(text, "EAGL::GCCT_RGBA8") == 0)
            return 5;
    }
    EAGL::PrintMessage(0, "INTERNAL ERROR: Invalid GeoPrimState value %s\n", text);
    return 0;
}
}

using namespace EAGL;

void GeoPrimStateExtension::SetRenderContextStates() {
    bool clockwise = gCullClockwise, zWrites = gZWritesEnable;
    if (gCurrentState.cullOverride)
        clockwise = gCurrentState.cullOverride == 2;
    if (gCurrentState.zWriteOverride)
        zWrites = gCurrentState.zWriteOverride == 1;
    if (gCurrentState.cull)
        GXSetCullMode(clockwise ? GX_CULL_FRONT : GX_CULL_BACK);
    else
        GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_TRUE, (GXCompare)gCurrentState.depthTest, zWrites ? GX_TRUE : GX_FALSE);
    GXSetColorUpdate(gColourWritesEnable ? GX_TRUE : GX_FALSE);
}

bool GeoPrimStateExtension::Use() const {
    bool result = true;
    AlphaWritesOverride override;
    if (!gStateInitialized) {
        gCurrentState = *this;
        unsigned char *p = (unsigned char *)&gCurrentState;
        unsigned char *end = p + sizeof(gCurrentState);
        while (p < end) {
            ++*p;
            ++p;
        }
        gStateInitialized = true;
    }
    bool clockwise = gCullClockwise;
    bool zWrites = gZWritesEnable;
    if (cullOverride)
        clockwise = cullOverride == 2;
    if (zWriteOverride)
        zWrites = zWriteOverride == 1;
    if (cull)
        GXSetCullMode(clockwise ? GX_CULL_FRONT : GX_CULL_BACK);
    else
        GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_TRUE, (GXCompare)depthTest, zWrites ? GX_TRUE : GX_FALSE);
    int activeBlend = blend;
    if (transparency != gCurrentState.transparency) {
        switch (transparency) {
        case TM_OPAQUE:
            activeBlend = -1;
            break;
        case TM_ALPHA:
            gCurrentState.blend = (AlphaBlendMode)(activeBlend + 1);
            break;
        case TM_CHROMAKEY:
            result = false;
            break;
        }
    }
    if (activeBlend != gCurrentState.blend || activeBlend == ABM_CUSTOM) {
        if (transparency == TM_ALPHA || activeBlend == -1) {
            GXBlendMode mode;
            GXBlendFactor source, destination;
            GXLogicOp logic;
            if (activeBlend == -1) {
                mode = GX_BM_NONE;
                source = GX_BL_ONE;
                destination = GX_BL_ZERO;
                logic = GX_LO_COPY;
            } else {
                logic = GX_LO_COPY;
                switch (blend) {
                case ABM_OFF:
                    mode = GX_BM_NONE;
                    source = GX_BL_ONE;
                    destination = GX_BL_ZERO;
                    break;
                case ABM_BLEND:
                    mode = GX_BM_BLEND;
                    source = GX_BL_SRCALPHA;
                    destination = GX_BL_INVSRCALPHA;
                    break;
                case ABM_ADD:
                    mode = GX_BM_BLEND;
                    source = GX_BL_SRCALPHA;
                    destination = GX_BL_ONE;
                    break;
                case ABM_ATTENUATE:
                    mode = GX_BM_BLEND;
                    source = GX_BL_SRCALPHA;
                    destination = GX_BL_ZERO;
                    break;
                case ABM_MODULATE:
                    mode = GX_BM_BLEND;
                    source = GX_BL_SRCCLR;
                    destination = GX_BL_ZERO;
                    break;
                case ABM_SUBTRACT:
                    mode = GX_BM_SUBTRACT;
                    source = GX_BL_ONE;
                    destination = GX_BL_ONE;
                    break;
                case ABM_CUSTOM:
                    mode = customMode;
                    source = customSource;
                    destination = customDestination;
                    logic = customLogic;
                    break;
                }
            }
            GXSetBlendMode(mode, source, destination, logic);
            GXSetZCompLoc(GX_FALSE);
        }
    }
    if (alphaCompare != gCurrentState.alphaCompare && alphaTest)
        gCurrentState.alphaTest = false;
    if (alphaMethod != gCurrentState.alphaMethod && alphaTest)
        gCurrentState.alphaTest = false;
    if (alphaTest != gCurrentState.alphaTest) {
        if (alphaTest)
            GXSetAlphaCompare((GXCompare)alphaMethod, (unsigned char)alphaCompare, GX_AOP_OR, GX_NEVER, 0);
        else
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    }
    RenderContextExtensionBase::GetAlphaWritesOverride(override);
    if (override == AWO_INHERIT && alphaWrites != gCurrentState.alphaWrites) {
        GXBool update = GX_TRUE;
        if (!alphaWrites)
            update = GX_FALSE;
        GXSetAlphaUpdate(update);
    }
    gCurrentState = *this;
    return result;
}

void GeoPrimStateExtension::SetCurrentVertex(unsigned int format, unsigned int type) {
    if (format != gVertexFormat || type != gVertexDataType) {
        if (type != (unsigned int)-1) {
            GXClearVtxDesc();
            if (format & (1u << 0))
                GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
            if (format & (1u << 1))
                GXSetVtxDesc(GX_VA_TEX0MTXIDX, GX_DIRECT);
            if (format & (1u << 2))
                GXSetVtxDesc(GX_VA_TEX1MTXIDX, GX_DIRECT);
            if (format & (1u << 3))
                GXSetVtxDesc(GX_VA_TEX2MTXIDX, GX_DIRECT);
            if (format & (1u << 4))
                GXSetVtxDesc(GX_VA_TEX3MTXIDX, GX_DIRECT);
            if (format & (1u << 5))
                GXSetVtxDesc(GX_VA_TEX4MTXIDX, GX_DIRECT);
            if (format & (1u << 6))
                GXSetVtxDesc(GX_VA_TEX5MTXIDX, GX_DIRECT);
            if (format & (1u << 7))
                GXSetVtxDesc(GX_VA_TEX6MTXIDX, GX_DIRECT);
            if (format & (1u << 8))
                GXSetVtxDesc(GX_VA_TEX7MTXIDX, GX_DIRECT);
            if (format & (1u << 9))
                GXSetVtxDesc(GX_VA_POS, (GXAttrType)type);
            if (format & (1u << 10))
                GXSetVtxDesc(GX_VA_NRM, (GXAttrType)type);
            if (format & (1u << 11))
                GXSetVtxDesc(GX_VA_NBT, (GXAttrType)type);
            if (format & (1u << 12))
                GXSetVtxDesc(GX_VA_CLR0, (GXAttrType)type);
            if (format & (1u << 13))
                GXSetVtxDesc(GX_VA_CLR1, (GXAttrType)type);
            if (format & (1u << 14))
                GXSetVtxDesc(GX_VA_TEX0, (GXAttrType)type);
            if (format & (1u << 15))
                GXSetVtxDesc(GX_VA_TEX1, (GXAttrType)type);
            if (format & (1u << 16))
                GXSetVtxDesc(GX_VA_TEX2, (GXAttrType)type);
            if (format & (1u << 17))
                GXSetVtxDesc(GX_VA_TEX3, (GXAttrType)type);
            if (format & (1u << 18))
                GXSetVtxDesc(GX_VA_TEX4, (GXAttrType)type);
            if (format & (1u << 19))
                GXSetVtxDesc(GX_VA_TEX5, (GXAttrType)type);
            if (format & (1u << 20))
                GXSetVtxDesc(GX_VA_TEX6, (GXAttrType)type);
            if (format & (1u << 21))
                GXSetVtxDesc(GX_VA_TEX7, (GXAttrType)type);
        }
        gVertexFormat = format;
        gVertexDataType = type;
    }
}

GeoPrimState::GeoPrimState() {}

GeoPrimState::~GeoPrimState() {}

bool GeoPrimState::SetPrimitiveType(PrimitiveType type) {
    if (type < 0 && type >= -4) {
        extension.primitive = PRIMITIVE_POINT_LIST;
        return false;
    }
    extension.primitive = type;
    return true;
}

bool GeoPrimState::GetPrimitiveType(PrimitiveType &value) const {
    value = extension.primitive;
    return true;
}

bool GeoPrimState::SetShading(Shading) { return false; }

bool GeoPrimState::SetCullEnable(bool value) {
    extension.cull = value;
    return true;
}

bool GeoPrimState::SetDepthTestMethod(DepthTestMethod value) {
    extension.depthTest = value;
    return true;
}

bool GeoPrimState::SetAlphaBlendMode(AlphaBlendMode value) {
    extension.blend = value;
    return true;
}

bool GeoPrimState::SetAlphaTestEnable(bool value) {
    extension.alphaTest = value;
    return true;
}

bool GeoPrimState::SetAlphaCompareValue(int value) {
    extension.alphaCompare = value;
    return true;
}

bool GeoPrimState::SetAlphaTestMethod(AlphaTestMethod value) {
    extension.alphaMethod = value;
    return true;
}

bool GeoPrimState::SetTextureEnable(bool) { return false; }

bool GeoPrimState::SetTextureCoordType(TextureCoordType) { return false; }

bool GeoPrimState::SetTransparencyMethod(TransparencyMethod value) {
    extension.transparency = value;
    return true;
}

bool GeoPrimState::GetTransparencyMethod(TransparencyMethod &value) const {
    value = extension.transparency;
    return true;
}

bool GeoPrimState::SetChromaColour(Colour) { return false; }

GeoPrimStateExtension::GeoPrimStateExtension() {
    primitive = PRIMITIVE_TRIANGLE_LIST;
    depthTest = DTM_LEQUAL;
    alphaCompare = 16;
    alphaMethod = ATM_GREATER;
    blend = ABM_OFF;
    transparency = TM_OPAQUE;
    cull = false;
    alphaTest = true;
    cullOverride = 0;
    alphaWrites = true;
    zWriteOverride = 0;
}

GeoPrimStateExtension::~GeoPrimStateExtension() {}

void GeoPrimStateExtension::SetZWritesEnable(bool enabled) {
    if (enabled)
        zWriteOverride = 1;
    else
        zWriteOverride = 2;
}

void GeoPrimStateExtension::SetCullDirection(CullDirection direction) {
    if (direction == CD_CLOCKWISE)
        cullOverride = 2;
    else
        cullOverride = 1;
}

void GeoPrimStateExtension::SetBlendMode(GXBlendMode mode, GXBlendFactor source, GXBlendFactor destination,
                                         GXLogicOp logic) {
    blend = ABM_CUSTOM;
    customMode = mode;
    customSource = source;
    customDestination = destination;
    customLogic = logic;
}

void GeoPrimStateExtension::GetCurrentVertex(unsigned int &format, unsigned int &type) {
    format = gVertexFormat;
    type = gVertexDataType;
}

void GeoPrimStateExtension::SetAttributeFormat(int format, GXAttr attr, GXCompCnt count, GXCompType type,
                                               unsigned char fractional) {
    GXSetVtxAttrFmt((GXVtxFmt)format, attr, count, type, fractional);
}

// Stand-in for code that the linker dropped: the name ends the file's pool and reads like one of the profiler's regions.
void GeoPrimStateExtension::UnknownProfile() {
    PrintMessage(0, "Set State");
}
