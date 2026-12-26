// FengInterface.cpp: CFengInterface, an FEng game interface drawing with EAGL.
// See docs/Frontend.md, docs/research/frontend-shell-state.md and docs/research/frontend-popup-list.md.
#include "FEString.h"
#include "FESimpleImage.h"
#include "profile.h"
#include <map>
#include "FEImage.h"
#include "FEGroup.h"
#include "FengInterface.h"
#include "Screen.h"
#include "Shell.h"
#include "FEColor.h"
#include "FengImage.h"
#include "Color.h"
#include "SpriteDraw.h"

char *TLT_LoadFileFromBigFile(char *, const char *, int *);
extern unsigned int g_ScreenWidth, g_ScreenHeight;
extern float g_fAuthoredWidth, g_fAuthoredHeight;

const int numPadFlags = 9;

// GetJoyPadMask gives the first pressed key's FEng input, so the second 120 is never reached.
SPadFlag padFlags[] = {
    {0, 114, 0x001}, {0, 115, 0x002}, {0, 116, 0x004}, {0, 117, 0x008}, {0, 118, 0x020},
    {0, 120, 0x400}, {0, 119, 0x010}, {0, 120, 0x200}, {0, 126, 0x010},
};

CFengInterface::CFengInterface(FEngine *owner) {
    g_ScreenWidth = CScreen::m_sWidth;
    g_ScreenHeight = CScreen::m_sHeight;
    contexts[0].transform.BuildIdentity();
    contexts[0].color = SFengColor(1.0f, 1.0f, 1.0f, 1.0f);
    viewTransform.BuildScale(g_ScreenWidth / g_fAuthoredWidth, g_ScreenHeight / g_fAuthoredHeight,
                             1.0f, 1.0f);
    viewTransform.AppendTranslate(g_ScreenWidth / 2, g_ScreenHeight / 2, 0.0f);
    engine = owner;
    bigFile = 0;
    lastStickX = 0;
    lastStickY = 0;
}

void CFengInterface::SetBigFilePtr(char *file) { bigFile = file; }
int CFengInterface::LoadResources(FEPackage *, long count, FEResourceRequest *requests) {
    int result = 1;
    for (long i = 0; i < count; i++) {
        char *file = strrchr(requests[i].name, '\\');
        if (file) {
            file++;
        } else {
            file = requests[i].name;
        }
        int loaded = 0;
        switch (requests[i].type) {
        case 1:
            loaded = LoadTexture(&requests[i], file);
            break;
        case 2:
            loaded = LoadFont(&requests[i], file);
            break;
        case 3:
            printf("** Don't know how to load model file '%s'\n", file);
            break;
        case 4:
            printf("** Don't know how to load movie file '%s'\n", file);
            break;
        case 5:
            printf("** Don't know how to load effect file '%s'\n", file);
            break;
        }
        if (!loaded) {
            result = 0;
        }
    }
    return result;
}
int CFengInterface::UnloadResources(FEPackage *, long count, FEResourceRequest *requests) {
    unknown_1870 = 0;
    for (long i = 0; i < count; i++) {
        switch (requests[i].type) {
        case 1:
            delete (CSprite *)requests[i].handle;
            delete[] (char *)requests[i].data;
            requests[i].data = 0;
            requests[i].handle = 0;
            break;
        case 2:
            delete (CFont *)requests[i].handle;
            requests[i].handle = 0;
            break;
        case 3:
            break;
        }
    }
    return 1;
}
int CFengInterface::GetPackageData(const char *name, unsigned char **data, bool &owned) {
    char *file = TLT_LoadFileFromBigFile(bigFile, name, 0);
    *data = (unsigned char *)file;
    owned = false;
    return (int)file;
}
static inline void SetVector(FEVector3 &v, float x, float y, float z) {
    v.x = x;
    v.y = y;
    v.z = z;
}
void CFengInterface::PackageWasLoaded(FEPackage *package) {
    FEObject *group = package->FindObjectByName("Quadrant Group");
    if (group) {
        FEVector3 upperLeft;
        FEVector3 upperRight;
        FEVector3 lowerLeft;
        FEVector3 lowerRight;
        SetVector(upperLeft, -160.0f, -120.0f, 100.0f);
        SetVector(upperRight, 160.0f, -120.0f, 100.0f);
        SetVector(lowerLeft, -160.0f, 120.0f, 100.0f);
        SetVector(lowerRight, 160.0f, 120.0f, 100.0f);
        switch (package->controlMask) {
        case 1:
            group->SetPosition(upperLeft, false);
            break;
        case 2:
            group->SetPosition(upperRight, false);
            break;
        case 4:
            group->SetPosition(lowerLeft, false);
            break;
        case 8:
            group->SetPosition(lowerRight, false);
            break;
        }
    }
    package->Update(engine, 0);
}
int CFengInterface::PackageWillUnload(FEPackage *) { return 1; }
void CFengInterface::BeginPackageRendering(FEPackage *) {}
void CFengInterface::EndPackageRendering(FEPackage *) {}

void CFengInterface::GenerateRenderContext(unsigned short index, FEObject *object) {
    GenerateXformMatrix(&contexts[index].transform, (FEObjData *)object->data, object->renderContext);
    contexts[index].color = *(FEColor *)object->data;
    contexts[index].color *= contexts[object->renderContext].color;
}
int CFengInterface::GetContextTransform(unsigned short index, FEMatrix4 &matrix) {
    EAGL::Transform *transform = &contexts[index].transform;
    matrix = *(FEMatrix4 *)transform;
    return 1;
}
void CFengInterface::GetViewTransformation(FEMatrix4 *matrix) { matrix->Identify(); }
void CFengInterface::RenderObject(FEObject *object) {
    switch ((FEObjectKind)object->type) {
    case FEObjectKindImage:
        RenderImage((FEImage *)object);
        break;
    case FEObjectKindSimpleImage:
        Render((FESimpleImage *)object);
        break;
    case FEObjectKindColoredImage:
        printf("RenderObject: colored image NOT IMPLEMENTED\n");
        break;
    case FEObjectKindString:
        RenderString((FEString *)object);
        break;
    case FEObjectKindModel:
        printf("RenderObject: model NOT IMPLEMENTED\n");
        break;
    case FEObjectKindList:
        printf("RenderObject: list NOT IMPLEMENTED\n");
        break;
    case FEObjectKindCodeList:
        printf("RenderObject: codelist NOT IMPLEMENTED\n");
        break;
    case FEObjectKindMovie:
        printf("RenderObject: movie NOT IMPLEMENTED\n");
        break;
    case FEObjectKindEffect:
        printf("RenderObject: effect NOT IMPLEMENTED\n");
        break;
    case FEObjectKindNone:
    case FEObjectKindGroup:
    case FEObjectKindCount:
    default:
        printf("RenderObject: unexpected type identifier (%d)!\n", object->type);
        break;
    }
}
unsigned long CFengInterface::GetJoyPadMask(unsigned char pad) {
    if (g_inputMgr.badControllerSet) {
        return 0;
    }
    unsigned long mask = 0;
    if (!g_inputMgr.IsReady(pad)) {
        return 0;
    }
    for (int i = 0; i < numPadFlags; i++) {
        if (g_inputMgr.GetValue(pad, padFlags[i].key)) {
            mask = padFlags[i].flag;
            break;
        }
    }
    int x = g_inputMgr.GetValue(pad, 129);
    int y = g_inputMgr.GetValue(pad, 130);
    if (mask == 0) {
        if (x < 0 && lastStickX >= 0) {
            mask |= 4;
        } else if (x > 0 && lastStickX <= 0) {
            mask |= 8;
        } else if (y < 0 && lastStickY >= 0) {
            mask |= 1;
        } else if (y > 0 && lastStickY <= 0) {
            mask |= 2;
        }
    }
    lastStickX = x;
    lastStickY = y;
    return mask;
}

void CFengInterface::NotificationMessage(unsigned long message, FEObject *object, unsigned long param, unsigned long package) {
    CUIObjectSet::iterator it = uiObjects.begin();
    CUIObjectSet::const_iterator end = uiObjects.end();
    for (; it != end; ++it)
        (*it)->ProcessUIEvent(message, param, object, (FEPackage *)package);
}
void CFengInterface::NotifySoundMessage(unsigned long message, FEObject *object, unsigned long param, unsigned long package) {
    CUIObjectSet::iterator it = uiObjects.begin();
    CUIObjectSet::const_iterator end = uiObjects.end();
    for (; it != end; ++it)
        (*it)->ProcessSoundEvent(message, param, object, (FEPackage *)package);
}

// Stand-in for a function the original linker dropped: the pool holds this string before RegisterUIObject's. The class
// table has FEGameInterface's own OutputWarning, so this one did not override it; its parameters are a guess.
void RemovedOutputWarning(const char *text) { printf("OutputWarning '%s'\n", text); }

void CFengInterface::RegisterUIObject(CUIObject *object) {
    printf(" Registering UI Object\n");
    uiObjects.insert(object);
}
void CFengInterface::ReplaceFilenameExtension(char *name, char *extension) {
    char *dot = strchr(name, '.');
    if (dot) {
        *dot = 0;
    }
    sprintf(name, "%s.%s", name, extension);
}
int CFengInterface::LoadTexture(FEResourceRequest *request, char *file) {
    ReplaceFilenameExtension(file, "gsh");
    char *data = TLT_LoadFileFromBigFile(bigFile, file, 0);
    request->handle = new ("source/UserInterface/FengInterface.cpp:519") CSprite((ShapeFile *)data);
    char *copy = (char *)DWI_alloc("source/UserInterface/FengInterface.cpp:523", strlen(file) + 1, 1024);
    strcpy(copy, file);
    request->data = copy;
    return 1;
}
int CFengInterface::LoadFont(FEResourceRequest *request, char *file) {
    ReplaceFilenameExtension(file, "gfn");
    char *data = TLT_LoadFileFromBigFile(bigFile, file, 0);
    request->handle = new ("source/UserInterface/FengInterface.cpp:547") CFont(data);
    request->data = 0;
    return 1;
}

void CFengInterface::GenerateXformMatrix(EAGL::Transform *transform, FEObjData *data, unsigned short parent) {
    transform->BuildScale(data->scale.x, data->scale.y, data->scale.z, 1.0f);
    transform->AppendTranslate(data->position.x, data->position.y, data->position.z);
    if (parent) {
        transform->PostMult(contexts[parent].transform);
    }
}

void CFengInterface::Render(FESimpleImage *image) {
    FEObjData *data = (FEObjData *)image->data;
    _spritepolyvert corners[4];
    corners[0].x = -0.5f; corners[0].y = -0.5f; corners[0].z = 0.0f;
    corners[1].x =  0.5f; corners[1].y = -0.5f; corners[1].z = 0.0f;
    corners[2].x =  0.5f; corners[2].y =  0.5f; corners[2].z = 0.0f;
    corners[3].x = -0.5f; corners[3].y =  0.5f; corners[3].z = 0.0f;
    EAGL::Transform transform;
    GenerateXformMatrix(&transform, data, image->renderContext);
    transform.PostMult(viewTransform);
    FEColor *color = (FEColor *)data;
    for (int i = 0; i <= 3; ++i) {
        COORD4 point;
        point.x = corners[i].x;
        point.y = corners[i].y;
        point.z = corners[i].z;
        point.w = 1.0f;
        transform.TransformPoint(point, point);
        corners[i].x = point.x;
        corners[i].y = point.y;
        corners[i].z = point.z;
        corners[i].color.r = color->r;
        corners[i].color.g = color->g;
        corners[i].color.b = color->b;
        corners[i].color.a = color->a;
    }
    CSprite::DrawPolyNoTex(corners, 4, CSprite::Polygon);
}

void CFengInterface::RenderImage(FEImage *image) {
    CSprite *sprite = (CSprite *)image->resourceData;
    if (!sprite) {
        printf("RenderImage: NULL sprite!\n");
        return;
    }

    ImageData *data = (ImageData *)image->data;
    COORD4 points[4];
    points[0].x = -0.5f; points[0].y = -0.5f; points[0].z = 0.0f; points[0].w = 1.0f;
    points[1].x =  0.5f; points[1].y = -0.5f; points[1].z = 0.0f; points[1].w = 1.0f;
    points[2].x =  0.5f; points[2].y =  0.5f; points[2].z = 0.0f; points[2].w = 1.0f;
    points[3].x = -0.5f; points[3].y =  0.5f; points[3].z = 0.0f; points[3].w = 1.0f;
    EAGL::Transform transform;
    GenerateXformMatrix(&transform, data, image->renderContext);
    transform.PostMult(viewTransform);
    for (int i = 0; i <= 3; ++i)
        transform.TransformPoint(points[i], points[i]);

    // The first sixteen bytes hold the integer BGRA channels.
    FEColor color;
    memcpy(&color, data, sizeof(color));
    FengColour colors[4];
    if (image->renderContext) {
        SFengColor tint;
        tint = color;
        tint *= contexts[image->renderContext].color;
        colors[1].packed = colors[2].packed = colors[3].packed = colors[0].packed =
            PackChannels((int)(tint.a * 255.0f), (int)(tint.r * 255.0f),
                         (int)(tint.g * 255.0f), (int)(tint.b * 255.0f));
    } else {
        colors[0].packed = colors[1].packed = colors[2].packed = colors[3].packed =
            PackChannels(color.a, color.r, color.g, color.b);
    }

    COORD2 uv[4];
    COORD2 corners[4];
    ((FengClearMemory)memset)(&corners[0], 0, sizeof(COORD2));
    corners[0].x = data->u0; corners[0].y = data->v0;
    ((FengClearMemory)memset)(&corners[1], 0, sizeof(COORD2));
    corners[1].x = data->u1; corners[1].y = data->v0;
    ((FengClearMemory)memset)(&corners[2], 0, sizeof(COORD2));
    corners[2].x = data->u1; corners[2].y = data->v1;
    ((FengClearMemory)memset)(&corners[3], 0, sizeof(COORD2));
    corners[3].x = data->u0; corners[3].y = data->v1;
    memcpy(uv, corners, sizeof(uv));
    sprite->DrawQuad(points, colors, uv);
}

void CFengInterface::RenderString(FEString *label) {
    char buffer[1024];
    label->text.Convert(buffer);
    FEObjData *data = (FEObjData *)label->data;
    COORD4 point;
    {
        COORD4 position;
        ((FengClearMemory)memset)(&position, 0, sizeof(position));
        position.x = data->position.x;
        position.y = data->position.y;
        position.w = 1.0f;
        point = position;
    }
    FEColor *color = (FEColor *)data;
    if (label->renderContext) {
        contexts[label->renderContext].transform.TransformPoint(point, point);
    }
    viewTransform.TransformPoint(point, point);

    CFont *font = (CFont *)label->resourceData;
    font->SetColor(CColor(color->r, color->g, color->b, color->a));
    if (CScreen::m_sVideoMode == 1) {
        font->SetScale(data->scale.x * 0.76f, data->scale.y * 1.15f);
    } else {
        font->SetScale(data->scale.x, data->scale.y);
    }
    // Reverse the two bits in each justification pair.
    unsigned long flags = label->unknown_68;
    unsigned int justify = 0;
    if (flags & 1) justify |= 2;
    if (flags & 2) justify |= 1;
    if (flags & 4) justify |= 8;
    if (flags & 8) justify |= 4;
    font->SetJustification(justify);
    font->DrawText(point.x, point.y, buffer);
}

void CFengInterface::DebugMessageQueued(unsigned long message, FEObject *from, FEPackage *, FEObject *to, unsigned long mask) {
    printf("FEng Queued msg %X, from %X to %X, mask is %X\n", message, from, to, mask);
}
void CFengInterface::DebugMessageProcessed(unsigned long message, FEObject *from, FEObject *to, FEPackage *, unsigned long mask) {
    printf("FEng Processed msg %X, from %X to %X, mask is %X\n", message, to, from, mask);
}

CFengInterface::~CFengInterface() {}

int CFengInterface::LocalizePackage(FEPackage *) { return 1; }
void CFengInterface::GetMouseInfo(FEMouseInfo &) {}
