// FengInterface.cpp: CFengInterface, an FEng game interface drawing with EAGL. This part has the package callbacks,
// render contexts, pad mask and messages. A string of a function the original linker dropped lies between this part's
// and the rest, FengInterfaceFiles.cpp's and FengInterfaceDraw.cpp's. Those two are apart because of it too: its odd size
// puts the first one's constants four bytes off the alignment the second one's need.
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

char *TLT_LoadFileFromBigFile(char *, const char *, int *);
extern unsigned int g_ScreenWidth, g_ScreenHeight;
extern float g_fAuthoredWidth, g_fAuthoredHeight;

extern const int numPadFlags;
const int numPadFlags = 9;

// GetJoyPadMask gives the first pressed key's FEng input, so the second 120 is never reached.
struct SPadFlag {
    unsigned short unknown_0;
    unsigned short key;
    unsigned long flag;
};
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
