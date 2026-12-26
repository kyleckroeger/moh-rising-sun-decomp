// shellManager.cpp: ShellManager, which owns the front end's engine, loader, factory and package handlers. This part starts
// and stops them, routes the engine's calls to the handlers and draws its objects. Two strings of a function the original
// linker dropped ("Mapping controllers for %d players") lie after its own, so the file stays in two parts:
// shellManagerScreens.cpp has the rest.
// AI-assisted GR8E69 reconstruction. See docs/Frontend.md, docs/research/frontend-shell-state.md and
// docs/research/frontend-popup-list.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "FEString.h"
#include "FESimpleImage.h"
#include "FEImage.h"
#include "FEGroup.h"
#include "MoviePlayerAlloc.h"
#include "CRC.h"
#include "ShellHandlerMap.h"
#include "PackageHandlers.h"
#include "GameSettings.h"
#include "Screen.h"
#include "GameLoop.h"
#include "Shell.h"
#include "ShellManager.h"
#include <string.h>
#include "FEngRender.h"
#include <stdio.h>
#include "FengImage.h"
#include "Color.h"
#include "PlayerObject.h"
#include "FELocalizer.h"
#include "GameSettingsViews.h"

extern unsigned int g_ScreenWidth, g_ScreenHeight;
extern float g_fAuthoredWidth, g_fAuthoredHeight;
extern char *g_LanguageDir[];
extern int g_bInMultiplayerMode, g_bCoopMultiplayer;
extern CInputManager g_inputMgr;
int BSObjectTriggerEvent(BSObject *, unsigned short, void *, BSObject *, bool);

ShellManager::ShellManager() {
    factory = 0;
    loader = 0;
    engine = 0;
    unplugged = 0;
    localizer = 0;
    mpPlayerCount = 0;
    lastStickX = 0;
    lastStickY = 0;
    savedProfilesCRC = 0;
    coopPausePlayer = 0;
    for (int i = 0; i < 64; ++i) {
        contexts[i].transform.BuildIdentity();
        contexts[i].color = SFengColor(1.0f, 1.0f, 1.0f, 1.0f);
    }
    viewTransform.BuildScale(g_ScreenWidth / g_fAuthoredWidth, g_ScreenHeight / g_fAuthoredHeight,
                             1.0f, 1.0f);
    viewTransform.AppendTranslate(g_ScreenWidth / 2, g_ScreenHeight / 2, 0.0f);
    updateOnce = 0;
    unknown_3bf8[0] = unknown_3bf8[1] = 0;
}

ShellManager::~ShellManager() {
    Shutdown();
}


// Startup indexes 20-byte player records relative to the menu data at +0x3201c.
struct ControllerSetup {
    unsigned char settings[8];
    struct Player {
        SMPPlayerData data;
        unsigned char unknown10[4];
    } players[4];
};
static inline ControllerSetup *ControllerSettings() {
    return (ControllerSetup *)g_GameSettings.profile->unknown_3201c;
}

int ShellManager::Startup(char *screen) {
    unknown_1c = 1;
    g_ScreenWidth = CScreen::m_sWidth;
    g_ScreenHeight = CScreen::m_sHeight;
    viewTransform.BuildScale(g_ScreenWidth / g_fAuthoredWidth, g_ScreenHeight / g_fAuthoredHeight,
                             1.0f, 1.0f);
    viewTransform.AppendTranslate(g_ScreenWidth / 2, g_ScreenHeight / 2, 0.0f);
    engine = new ("source/UserInterface/shellManager.cpp:101") FEngine;
    factory = new ("source/UserInterface/shellManager.cpp:102") ShellFactory;
    loader = new ("source/UserInterface/shellManager.cpp:103") ShellLoader;
    factory->Startup();
    loader->Startup();
    localizer = new ("source/UserInterface/shellManager.cpp:107") FELocalizer;
    if (g_GameSettings.CurrentLevelIsShell())
        InitLocalizer("shell.loc", g_LanguageDir[g_GameSettings.profile->language]);
    else
        InitLocalizer("pause.loc", g_LanguageDir[g_GameSettings.profile->language]);
    unplugged = new ("source/UserInterface/shellManager.cpp:122") CUnplugged;
    unplugged->Init();
    engine->game = this;
    engine->SetExecution(true);
    unknown_3bc8 = 0;
    controllerBad = 0;
    badPort = -1;
    joinScreens = 0;
    ResetActiveControllerIndicies();
    ResetCoopJoinInfo(-1);

    if (g_bInMultiplayerMode) {
        SetNumberJoyPads(g_GameSettings.profile->unknown_3201c[0]);
    } else if (g_bCoopMultiplayer) {
        SetNumberJoyPads(2);
    } else {
        int shell = g_GameFlow.levelIsShell;
        if (shell && !g_GameSettings.WasLastGameSinglePlayer()) {
            g_inputMgr.controllerChecksEnabled = 0;
            unknown_3bc8 = 1;
            int count = g_GameSettings.profile->unknown_3201c[0];
            int mask = 0;
            SetNumberJoyPads(count);
            if (g_GameSettings.profile->field_32074 & 0x40000000) {
                for (int i = 0; i < count; ++i) {
                    SMPPlayerData *player = &ControllerSettings()->players[i].data;
                    g_inputMgr.SetController(i, player->unknown_e[1]);
                    activeControllers[i] = player->unknown_e[1];
                    mask |= 1 << i;
                }
            } else if (g_GameSettings.profile->field_32074 & 0x08000000) {
                for (int i = 0; i < 2; ++i) {
                    ControllerSetup *settings = ControllerSettings();
                    unsigned char index = g_GameSettings.profile->profileIndex[(unsigned char)i];
                    SMPPlayerData *player = &settings->players[index].data;
                    g_inputMgr.SetController(i, player->unknown_e[1]);
                    coopJoin[i].port = player->unknown_e[1];
                    mask |= 1 << i;
                }
            }
            g_GameSettings.profile->unknown_321e5 = mask;
        } else if (g_GameFlow.levelIsShell) {
            g_inputMgr.CheckControllers(false);
        } else {
            signed char port = g_GameSettings.profile->unknown_321e4;
            if (port != -1 && g_StaticScreen.intro != LegalIntro)
                g_inputMgr.SetSPLockedPort(port);
        }
    }
    if (screen)
        engine->QueuePackagePush(screen, 0, 255);
    return 0;
}

int ShellManager::Shutdown() {
    {
        ShellHandlerMap::iterator it = handlers.begin();
        ShellHandlerMap::iterator end = handlers.end();
        for (; it != end; ++it) {
            factory->DestroyPackageHandler((*it).second);
        }
    }
    handlers.clear();
    delete unplugged;
    delete engine;
    delete factory;
    delete localizer;
    delete loader;
    unplugged = 0;
    engine = 0;
    factory = 0;
    localizer = 0;
    loader = 0;
    return 0;
}
void ShellManager::Process(unsigned int ticks) {
    if (updateOnce) {
        engine->Update(1);
        updateOnce = 0;
    } else {
        if (inMultiplayer) {
            DoMPJoinScreenUpdate();
        } else if (inCoop) {
            DoCoopJoinScreenUpdate();
        }
        UpdateUnplugged();
        if (!unknown_3bc8) {
            if (inCoop) {
                DoCoopPackageControlMaskUpdating();
                DoCoopJoinInfoUpdating();
            }
            if (!unknown_3bc8 && (inMultiplayer || inCoop)) {
                DoPackageControlMaskUpdating();
            }
        }
        engine->Update(ticks);
    }
    factory->Process();
    loader->Process();
    if (g_GameFlow.levelIsShell && g_inputMgr.GetValue(0, 128)) {
        MoveShellCamera();
    }
}

void ShellManager::UpdateUnplugged() {
    if (inMultiplayer && unknown_3bc8) DoMPControllerChecks();
    else if (inCoop && unknown_3bc8) DoCoopControllerChecks();
    else {
        CInputManager *input = &g_inputMgr;
        signed char none = -1;
        badPort = none;
        controllerBad = 0;
        if (input->GetDeviceCount() == 0) {
            badPort = none;
            controllerBad = 1;
            input->SetBadControllerPort(255);
        }
    }
}
void ShellManager::Draw() {
    engine->Render();
    DrawUnplugged();
}
void ShellManager::DrawUnplugged() {}
int ShellManager::GetPackageData(const char *name, unsigned char **data, bool &owned) { return loader->LoadPackage(name, data, owned); }
int ShellManager::LoadResources(FEPackage *package, long count, FEResourceRequest *requests) { return loader->LoadResources(package, count, requests); }
int ShellManager::UnloadResources(FEPackage *package, long count, FEResourceRequest *requests) { return loader->UnloadResources(package, count, requests); }

void ShellManager::PackageWasLoaded(FEPackage *package) {
    PackageHandler *handler = factory->CreatePackageHandler(package->name);
    if (handler) {
        handler->package = package;
        handler->engine = engine;
        handler->shell = this;
        handler->Init(package->name);
        handlers.insert(_STL::make_pair(package, handler));
    }
    package->Update(engine, 0);
}
int ShellManager::PackageWillUnload(FEPackage *package) {
    ShellHandlerMap::iterator it = handlers.find(package);
    if (it != handlers.end()) {
        PackageHandler *handler = (*it).second;
        handlers.erase(it);
        factory->DestroyPackageHandler(handler);
    }
    return 1;
}
void ShellManager::NotificationMessage(unsigned long message, FEObject *object, unsigned long param, unsigned long package) {
    ShellHandlerMap::iterator it = handlers.find((FEPackage *)package);
    if (it != handlers.end()) {
        (*it).second->HandleEvent(message, object, param);
    }
}
void ShellManager::NotifySoundMessage(unsigned long message, FEObject *object, unsigned long param, unsigned long package) {
    ShellHandlerMap::iterator it = handlers.find((FEPackage *)package);
    if (it != handlers.end()) {
        (*it).second->HandleSoundEvent(message, object);
    }
}

void ShellManager::BeginPackageRendering(FEPackage *) {}

void ShellManager::PerformPostDrawUpdates() {
    ShellHandlerMap::iterator it = handlers.begin();
    ShellHandlerMap::iterator end = handlers.end();
    for (; it != end; ++it) {
        (*it).second->HandleTick();
    }
}

void ShellManager::EndPackageRendering(FEPackage *) {}

// The menu compares precomputed FE identifiers, including two runs of numbered cheats.
int ShellManager::CheckIfValidPassword(char *input) {
    int recognized = 1;
    unsigned long id = FEHashUpper(input);
    if (id == 0xcbd17f55UL) g_GameSettings.ActivateCheatNamed_All();
    else if (id == 0x5029cc54UL) g_GameSettings.ActivateCheatNamed_Unlock();
    else if (id == 0x896b7366UL) g_GameSettings.ActivateCheatNamed_BeatTheLevel();
    else if (id == 0x56fc368aUL) g_GameSettings.AddCheat(1);
    else if (id == 0x03368d06UL) g_GameSettings.AddCheat(0);
    else if (id == 0x037d5af2UL) g_GameSettings.AddCheat(2);
    else if (id == 0x2b9cc6f3UL) g_GameSettings.AddCheat(3);
    else if (id == 0x00197b3cUL) g_GameSettings.AddCheat(4);
    else if (id == 0x03c227ffUL) g_GameSettings.AddCheat(5);
    else if (id == 0x9482b86fUL) g_GameSettings.AddCheat(6);
    else if (id == 0xe869d98fUL) g_GameSettings.AddCheat(7);
    else if (id == 0x042e6e73UL) g_GameSettings.AddCheat(8);
    else if (id == 0x0281e98eUL) g_GameSettings.AddCheat(9);
    else if (id == 0x5206d3c8UL) g_GameSettings.AddCheat(10);
    else if (id == 0x027a32c7UL) g_GameSettings.AddCheat(12);
    else if (id == 0x027a32c8UL) g_GameSettings.AddCheat(13);
    else if (id == 0x027a32c9UL) g_GameSettings.AddCheat(14);
    else if (id == 0x027a32caUL) g_GameSettings.AddCheat(15);
    else if (id == 0x027a32cbUL) g_GameSettings.AddCheat(16);
    else if (id == 0x027a32ccUL) g_GameSettings.AddCheat(17);
    else if (id == 0x027a32cdUL) g_GameSettings.AddCheat(18);
    else if (id == 0x027a32ceUL) g_GameSettings.AddCheat(19);
    else if (id == 0x027a32cfUL) g_GameSettings.AddCheat(20);
    else if (id == 0x51c08bd7UL) g_GameSettings.AddCheat(21);
    else if (id == 0x51c08bd8UL) g_GameSettings.AddCheat(22);
    else if (id == 0x51c08bd9UL) g_GameSettings.AddCheat(23);
    else if (id == 0x51c08bdaUL) g_GameSettings.AddCheat(24);
    else if (id == 0x51c08bdbUL) g_GameSettings.AddCheat(25);
    else if (id == 0x51c08bdcUL) g_GameSettings.AddCheat(26);
    else if (id == 0x51c08bddUL) g_GameSettings.AddCheat(27);
    else if (id == 0x51c08bdeUL) g_GameSettings.AddCheat(28);
    else if (id == 0x51c08bdfUL) g_GameSettings.AddCheat(29);
    else if (id == 0x02df9e54UL) g_GameSettings.ActivateCheatNamed_HugeArms();
    else if (id == 0x51c08bf8UL) g_GameSettings.AddCheat(31);
    else recognized = 0;
    return recognized;
}

// Both original calls clear CR1 as for a variadic callee.
void ShellManager::GenerateXformMatrix(EAGL::Transform *matrix, FEObjData *data, unsigned short parent) {
    COORD4 rotation;
    COORD4 translation;
    ((FengClearMemory)memset)(&translation, 0, sizeof(translation));
    translation.x = data->rotation.x;
    translation.y = data->rotation.y;
    translation.z = data->rotation.z;
    translation.w = data->rotation.w;
    rotation = translation;
    ((FengClearMemory)memset)(&translation, 0, sizeof(translation));
    translation.w = 1.0f;
    matrix->BuildScale(data->scale.x, data->scale.y, data->scale.z, 1.0f);
    matrix->PrependQuatTrans(&rotation, &translation);
    matrix->AppendTranslate(data->position.x, data->position.y, data->position.z);
    if (parent)
        matrix->PostMult(contexts[parent].transform);
}

void ShellManager::GenerateRenderContext(unsigned short index, FEObject *object) {
    GenerateXformMatrix(&contexts[index].transform, (FEObjData *)object->data, object->renderContext);
    contexts[index].color = *(FEColor *)object->data;
    contexts[index].color *= contexts[object->renderContext].color;
}

int ShellManager::GetContextTransform(unsigned short index, FEMatrix4 &matrix) {
    EAGL::Transform *transform = &contexts[index].transform;
    matrix = *(FEMatrix4 *)transform;
    return 1;
}

void ShellManager::RenderObjectList(FEObjectListEntry *objects, unsigned long count) {
    if (count) {
        do {
            --count;
            RenderObject((FEObject *)objects[count].object);
        } while (count);
    }
}

void ShellManager::RenderObject(FEObject *object) {
    switch ((FEObjectKind)object->type) {
    case FEObjectKindImage:
        RenderImage((FEImage *)object);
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
    case FEObjectKindSimpleImage:
        RenderSimpleImage((FESimpleImage *)object);
        break;
    case FEObjectKindNone:
    case FEObjectKindGroup:
    case FEObjectKindCount:
    default:
        printf("RenderObject: unexpected type identifier (%d)!\n", object->type);
        break;
    }
}

void ShellManager::RenderImage(FEImage *image) {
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

// Inferred inline helpers.
static inline int AtLeastZero(int value) { return value < 0 ? 0 : value; }
static inline int ClampChannel(int value) { return value > 255 ? 255 : AtLeastZero(value); }

void ShellManager::RenderString(FEString *label) {
    char buffer[1024];
    label->text.Convert(buffer);
    FEObjData *data = (FEObjData *)label->data;
    COORD4 point = {data->position.x, data->position.y, data->position.z, 1.0f};
    // The first sixteen bytes hold the integer BGRA channels.
    FEColor color;
    memcpy(&color, data, sizeof(color));
    if (label->renderContext) {
        contexts[label->renderContext].transform.TransformPoint(point, point);
        color.r = (int)(contexts[label->renderContext].color.r * color.r);
        color.g = (int)(contexts[label->renderContext].color.g * color.g);
        color.b = (int)(contexts[label->renderContext].color.b * color.b);
        color.a = (int)(contexts[label->renderContext].color.a * color.a);
    }
    viewTransform.TransformPoint(point, point);

    CFont *font = (CFont *)label->resourceData;
    font->SetColor(CColor(ClampChannel(color.r), ClampChannel(color.g),
                         ClampChannel(color.b), ClampChannel(color.a)));
    if (CScreen::m_sVideoMode == 1) {
        if (!label->resourceHandle)
            font->SetScale(data->scale.x * 0.76f, data->scale.y * 1.15f);
        else
            font->SetScale(data->scale.x, data->scale.y * 1.15f);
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

void ShellManager::RenderSimpleImage(FESimpleImage *image) {
    CSprite sprite(0, CSprite::SpriteLoadUnknown1);
    CSprite &renderer = sprite;
    FEObjData *data = (FEObjData *)image->data;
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

    renderer.DrawQuadNoTex(points, colors);
}

void ShellManager::GetViewTransformation(FEMatrix4 *matrix) { matrix->Identify(); }

void ShellManager::MoveShellCamera() {
    BSObject *owner = (BSObject *)g_pPlayers[0]->field_d48;
    if (owner)
        BSObjectTriggerEvent(owner, 341, 0, owner, true);
}

// The record is declared the same way in fenginterface_render.cpp.
struct SPadFlag {
    unsigned short unknown_0;
    unsigned short key;
    unsigned long flag;
};
extern SPadFlag padFlags[];
extern const int numPadFlags; // Inferred name; read-only data at 0x802ad5a4.
unsigned long ShellManager::GetJoyPadMask(unsigned char pad) {
    if (g_inputMgr.badControllerSet) return 0;
    unsigned long mask = 0;
    if (!g_inputMgr.IsReady((signed char)pad)) return 0;
    for (int i = 0; i < numPadFlags; ++i) {
        if (g_inputMgr.GetValue(pad, padFlags[i].key)) {
            mask = padFlags[i].flag;
            break;
        }
    }
    int x = g_inputMgr.GetValue(pad, 0x81);
    int y = g_inputMgr.GetValue(pad, 0x82);
    if (!mask) {
        if (x < -63) mask = 4;
        else if (x > 63) mask = 8;
        else if (y < -63) mask = 1;
        else if (y > 63) mask = 2;
    }
    lastStickX = x;
    lastStickY = y;
    return mask;
}

unsigned long ShellManager::GetCombinedJoyPadActiveMask() const {
    if (engine) return engine->GetCombinedJoyPadActiveMask();
    return 0xffff;
}
void ShellManager::GetMouseInfo(FEMouseInfo &) {}
void ShellManager::SetMovieName(int, char *) {}

int TLT_FileExists(const char *);
void SOUND_PauseAll(bool);

bool Shell_LoadLevelMovieCallback(CMoviePlayer *) {
    g_inputMgr.Update(1.0f);
    for (int i = 0; ; ++i) {
        CInputManager *input = &g_inputMgr;
        if (i >= input->GetDeviceCount())
            break;
        if (input->GetValue(i, 112) || input->GetValue(i, 119))
            return false;
    }
    return true;
}

bool ShellManager::PlayMovie(_ShellMoviePaths *paths, bool pause) {
    bool result = false;
    if (!g_GameSettings.CurrentLevelIsShell())
        return false;
    char *extension = strrchr(paths->movie, '.');
    if (extension)
        strcpy(extension, ".MAD");
    if (TLT_FileExists(paths->movie)) {
        if (pause)
            SOUND_PauseAll(true);
        CMoviePlayer player;
        SCoreGameSettings *settings = g_GameSettings.profile;
        // The demo has an additional SKU and language gate.
        if (settings->profiles[settings->profileIndex[0]].languageSelected &&
            (&movies.demo != paths || (g_GameSettings.skuType == 1 &&
                                      settings->language != 0 && settings->language != 1))) {
            player.SetupSubtitle(false, paths->text, movies.fontName, movies.backName, paths->time, settings->language);
        }
        result = player.PlayMovie(0, 0, paths->movie, Shell_LoadLevelMovieCallback);
        updateOnce = 1;
        if (pause)
            SOUND_PauseAll(false);
    }
    return result;
}

bool ShellManager::PlayMovie(EMovieType type, int index, bool flag) { return PlayMovie(movies.GetMoviePathsStruct(type, index), flag); }
FENode *ShellManager::GetPauseScreen() {
    FENode *result = 0;
    FEList *list = &engine->packages;
    if (list) result = list->FindNode("Pause.fng");
    return result;
}
void ShellManager::SetNumberJoyPads(unsigned char count) {
    if (engine) {
        if (count) engine->SetNumJoyPads(count);
        else engine->ResetJoyPad();
    }
}
int ShellManager::LocalizePackage(FEPackage *package) {
    LocalizeObjects((FEObject *)package->objectList.head);
    return 0;
}
