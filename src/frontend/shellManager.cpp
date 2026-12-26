// shellManager.cpp: ShellManager, which owns the front end's engine, loader, factory and package handlers.
// AI-assisted GR8E69 reconstruction. See docs/Frontend.md, docs/research/frontend-shell-state.md,
// docs/research/frontend-popup-list.md, docs/research/frontend-mp-options.md and docs/research/frontend-screens.md.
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
#include "SoundControls.h"
#include "SoundAliasEvent.h"
#include "Moh3SoundEvents.h"
#include "StringCRC.h"

void DebugMsg(const char *, ...);
extern "C" int strcasecmp(const char *, const char *);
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

// Stand-in for a function the original linker dropped: the pool holds these two strings before LocalizeObjects's.
// The name is a guess.
void RemovedMapControllers(int players) {
    printf("Checking for attached controllers...\n");
    printf("Mapping controllers for %d players\n", players);
}

int ShellManager::LocalizeObjects(FEObject *object) {
    char buffer[256];
    memset(buffer, 0, sizeof(buffer));
    if (!engine) {
        printf("ShellManager::LocalizePackage: No Feng Engine passed, so returning without doing anything.\n");
        return 0;
    }
    while (object) {
        if (object->type == 5) {
            LocalizeObjects((FEObject *)((FEGroup *)object)->childList.head);
        } else if (object->type == 2) {
            FEString *field = (FEString *)object;
            if (!field) {
                printf("Error: Could not convert FEng string %s.\n", object->name);
                object = (FEObject *)object->next;
                continue;
            }
            char *label = field->label;
            if (!label) {
                char warning[256];
                memset(warning, 0, sizeof(warning));
                sprintf(warning, "FEString %s has no label.\n", field->name);
            }
            FEWideString *text = localizer->GetString(label, 0);
            if (!text) {
                char original[1024];
                memset(original, 0, sizeof(original));
                field->text.Convert(original);
                if (strlen(label) > 1)
                    printf("\n####### WARNING: No entry in localize.txt for >%s<.\n####### Original Text was >%s<\n", label, original);
            } else {
                field->text = text->text;
                field->flags |= 0x00400000;
            }
        }
        object = (FEObject *)object->next;
    }
    return 0;
}

void TLT_ForceLoadFileNormalLocked(bool);
void *TLT_LoadFileNormal(const char *, int *, int);
void TLT_CloseFile(void *);

int ShellManager::InitLocalizer(const char *file, const char *language) {
    if (!file || !language)
        return -1;
    if (localizer->numStrings)
        return -1;
    char path[512], message[512];
    sprintf(path, "Global%s%s%s%s", "@", language, "@", file);
    int size = 0;
    TLT_ForceLoadFileNormalLocked(true);
    void *data = TLT_LoadFileNormal(path, &size, 0);
    TLT_ForceLoadFileNormalLocked(false);
    if (!data) {
        sprintf(message, "ERROR: Failed to load string location file %s\n", path);
        return -1;
    }
    if (!localizer->ReadLocaleData(data, size)) {
        sprintf(message, "ERROR: Failed to load string location file %s\n", path);
        TLT_CloseFile(data);
        return -1;
    }
    TLT_CloseFile(data);
    return 0;
}

void ShellManager::DebugMessageQueued(unsigned long message, FEObject *from, FEPackage *, FEObject *to, unsigned long mask) {
    DebugMsg("FEng Queued msg %X, from %X to %X, mask is %X\n", message, from, to, mask);
}
void ShellManager::DebugMessageProcessed(unsigned long message, FEObject *from, FEObject *to, FEPackage *, unsigned long mask) {
    DebugMsg("FEng Processed msg %X, from %X to %X, mask is %X\n", message, to, from, mask);
}

void ShellManager::Reset(const char *screen) {
    int popped = 0;
    FEPackage *package = (FEPackage *)engine->packages.head;
    if (package) {
        popped = 1;
        for (; package; package = (FEPackage *)package->next) engine->QueuePackagePop(package);
    }
    if (popped) Process(20);
    if (screen) engine->QueuePackagePush(screen, 0, 255);
    engine->resetRequested = 1;
}

int ShellManager::HasScreen(const char *name) {
    int found = 0;
    FEPackage *next;
    for (FEPackage *p = (FEPackage *)engine->packages.head; p; p = next) {
        next = (FEPackage *)p->next;
        if (strcasecmp(p->fileName, name) == 0) {
            found = 1;
            break;
        }
    }
    return found;
}
void ShellManager::InitMovies() {
    CShellMovieSettings *settings = &movies;
    if (!settings->loaded) {
        CConfigFile config("data\\game.cfg");
        settings->Load(config);
    }
}

static inline void SetAlias(SoundAliasEvent &event, const char *name) { event.alias = GetStringCRC(name); }

void ShellManager::PlayShellSound(EShellSoundType type) {
    SoundAliasEvent sound;
    if (g_GameFlow.levelIsShell) {
        switch ((int)type) {
        case 0: SetAlias(sound, "ToggleOff"); break;
        case 1: SetAlias(sound, "ToggleOn"); break;
        case 2: SetAlias(sound, "ProjectorOn"); break;
        case 3: SetAlias(sound, "ProjectorScreenUp"); break;
        case 4: SetAlias(sound, "CodeAccept"); break;
        case 5: SetAlias(sound, "CodeReject"); break;
        case 6: SetAlias(sound, "SliderUp"); break;
        case 7: SetAlias(sound, "SliderDown"); break;
        case 8: SetAlias(sound, "PaperPU"); break;
        case 9: SetAlias(sound, "DrumBack"); break;
        case 10: SetAlias(sound, "DrumMvmt"); break;
        case 11: SetAlias(sound, "DrumSelect"); break;
        case 14: SetAlias(sound, "TypeKey"); break;
        case 15: SetAlias(sound, "TypeKeyBack"); break;
        case 16: SetAlias(sound, "TypeKeyEnd"); break;
        default: return;
        }
    } else {
        switch ((int)type) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 10:
        case 15:
            SetAlias(sound, "MenuSelect");
            break;
        case 9:
        case 11:
        case 14:
        case 16:
            SetAlias(sound, "Pause");
            break;
        default:
            return;
        }
    }
    sound.SendEvent();
}

void ShellManager::Push(const char *name) {
    if (name) engine->QueuePackagePush(name, 0, 255);
}
void ShellManager::Swap(const char *name, FEPackage *package) { engine->QueuePackageSwitch(name, package); }

void ShellManager::DoPackageControlMaskUpdating() {
    FEList *list = &engine->packages;
    if (list) {
        const char *splitName = "4WaySplit.fng";
        if (list->FindNode(splitName) || list->FindNode("Coop4WaySplit.fng")) {
            static const unsigned long szMPJoinNameHash = FEHashUpper("MPJoin.fng");
            static const unsigned long szMPWaitingNameHash = FEHashUpper("MPWaitingJoin.fng");
            static const unsigned long szMPFourWaySplitNameHash = FEHashUpper(splitName);
            static const unsigned long szMPCoopFourWaySplitNameHash = FEHashUpper("Coop4WaySplit.fng");
            unsigned char ports = 15;
            coopJoinBits &= ~ports;
            for (FEPackage *p = (FEPackage *)list->head; p; p = (FEPackage *)p->next) {
                if (p->hash == szMPJoinNameHash || p->hash == szMPWaitingNameHash) {
                    int device = g_inputMgr.FindDeviceIDFromPortNum(p->groupId);
                    if (device != -1) {
                        int mask = 1 << device;
                        p->controlMask = mask;
                        if (p->hash == szMPWaitingNameHash) coopJoinBits |= mask;
                    }
                }
                if (p->hash == szMPFourWaySplitNameHash || p->hash == szMPCoopFourWaySplitNameHash) {
                    p->controlMask = 255;
                    p->groupId = -1;
                }
            }
        }
    }
}

void ShellManager::DoCoopPackageControlMaskUpdating() {
    if (GetNumCoopPlayers() != 1) return;
    FEList *list = &engine->packages;
    if (list) {
        static unsigned int szMPJoinNameHash = FEHashUpper("MPJoin.fng");
        static unsigned int szMPWaitingJoinNameHash = FEHashUpper("MPWaitingJoin.fng");
        FEPackage *waiting = 0;
        FEPackage *p;
        for (p = (FEPackage *)list->head; p; p = (FEPackage *)p->next) {
            if (p->hash != szMPWaitingJoinNameHash) continue;
            waiting = p;
            break;
        }
        if (waiting) {
            unsigned int joinHash = szMPJoinNameHash;
            for (p = (FEPackage *)list->head; p; p = (FEPackage *)p->next) {
                if (p->hash == joinHash) {
                    p->controlMask = ~(unsigned char)waiting->controlMask & 15;
                    break;
                }
            }
        }
    }
}

// Both player slots go through one setter: the unchanged one is read and written back. Name inferred.
static inline void SetProfileIndices(signed char first, signed char second) {
    g_GameSettings.profile->profileIndex[0] = first;
    g_GameSettings.profile->profileIndex[1] = second;
}

void ShellManager::DoCoopJoinInfoUpdating() {
    for (int i = 0; i < 2; ++i) {
        if (coopJoin[i].port != -1) {
            unsigned char device = g_inputMgr.FindDeviceIDFromPortNum(coopJoin[i].port);
            coopJoin[i].mask = 1 << device;
            if (i == 0) {
                SetProfileIndices(device, g_GameSettings.profile->profileIndex[1]);
            } else if (i == 1) SetProfileIndices(g_GameSettings.profile->profileIndex[0], device);
        }
    }
}

void ShellManager::DoMPJoinScreenUpdate() {
    if (!inMultiplayer || unknown_3bc8)
        return;
    FEPackageList *list = (FEPackageList *)&engine->packages;
    if (!list)
        return;
    FEPackage *split = (FEPackage *)((FEList *)list)->FindNode("4WaySplit.fng");
    if (!split)
        return;
    int ports = (unsigned char)g_inputMgr.GetNumPorts();
    for (int i = 0; i < ports; ++i) {
        if (g_inputMgr.IsActive(i)) {
            if (!list->FindPackage(i)) {
                int device = g_inputMgr.FindDeviceIDFromPortNum(i);
                engine->QueuePackagePush("MPJoin.fng", split, 1 << device);
                ++joinScreens;
            }
        } else {
            FEPackage *package = list->FindPackage(i);
            if (package) {
                engine->QueuePackagePop(package);
                --joinScreens;
            }
        }
    }
}

void ShellManager::DoMPControllerChecks() {}
void ShellManager::RemoveMPViewPorts() {
    if (engine) {
        FEPackageList *list = (FEPackageList *)&engine->packages;
        if (list) {
            unsigned long viewport = FEHashUpper("MPJoin.fng");
            unsigned long split = FEHashUpper("MPWaitingJoin.fng");
            for (int i = 0; i < (unsigned char)g_inputMgr.GetNumPorts(); i++) {
                FEPackage *p = list->FindPackage((unsigned char)i);
                if (p && (p->hash == viewport || p->hash == split)) engine->QueuePackagePop(p);
            }
        }
    }
}
void ShellManager::ResetActiveControllerIndicies() {
    for (int i = 0; i < 4; i++) activeControllers[i] = -1;
}
void ShellManager::SetActiveControllerIndicies() {
    ResetActiveControllerIndicies();
    FEPackageList *list = (FEPackageList *)&engine->packages;
    if (list) {
        signed char count = 0;
        for (int i = 0; i <= 3; i++) {
            if ((coopJoinBits >> i) & 1) {
                FEPackage *package = list->FindPackage("MPWaitingJoin.fng", i);
                if (package) activeControllers[count++] = package->groupId;
            }
        }
    }
}

// Accessor inferred from the code around the loop; its name is not in the symbols.
static inline signed char GroupId(const FEPackage *package) { return package->groupId; }

void ShellManager::DoCoopJoinScreenUpdate() {
    if (!inCoop || unknown_3bc8)
        return;
    FEList *list = &engine->packages;
    if (!list || !list->FindNode("Coop4WaySplit.fng"))
        return;
    for (int i = 0; i < 2; ++i) {
        if (!coopJoin[i].package || coopJoin[i].port == -1 || g_inputMgr.IsActive(coopJoin[i].port))
            continue;
        static const unsigned long szMPWaitingNameHash = FEHashUpper("MPWaitingJoin.fng");
        for (FEPackage *p = (FEPackage *)list->head; p; p = (FEPackage *)p->next) {
            if (p->hash == szMPWaitingNameHash && GroupId(p) == coopJoin[i].port) {
                DoCoopUnjoin(p, GroupId(p));
                engine->QueueMessage(FEHashUpper("Feng Player Unjoin"), 0, p, (FEObject *)-3, 0);
            }
        }
    }
}

void ShellManager::DoCoopControllerChecks() {}
void ShellManager::ResetCoopJoinInfo(signed char index) {
    if (index == -1) {
        for (unsigned char i = 0; i <= 1; i++) {
            coopJoin[i].package = 0;
            coopJoin[i].port = -1;
            coopJoin[i].mask = 0;
        }
    } else {
        coopJoin[index].package = 0;
        coopJoin[index].port = -1;
        coopJoin[index].mask = 0;
    }
}

void ShellManager::ResetCoopJoinInfoFromPortNum(unsigned char port) {
    for (unsigned char i = 0; i < 2; ++i) {
        if (coopJoin[i].port == port) {
            coopJoin[i].package = 0;
            coopJoin[i].port = -1;
            coopJoin[i].mask = 0;
            break;
        }
    }
}
void ShellManager::SetCoopJoinInfo(FEPackage *package, unsigned long mask) {
    int i;
    for (i = 0; i < 2; ++i) {
        if (!coopJoin[i].package) break;
    }
    coopJoin[i].package = package;
    unsigned char device = GetDeviceIndexFromControlMask(package->controlMask);
    coopJoin[i].port = g_inputMgr.GetPortNum(device);
    if (i == 0) {
        SetProfileIndices(device, g_GameSettings.profile->profileIndex[1]);
    } else if (i == 1) SetProfileIndices(g_GameSettings.profile->profileIndex[0], device);
    coopJoin[i].mask = mask;
}

int ShellManager::IsCoopOnTop(unsigned char mask) {
    unsigned char port = GetPortNumFromControlMask(mask);
    return coopJoin[0].port == port;
}
int ShellManager::IsCoopOnTopFromPortNum(unsigned char port) { return coopJoin[0].port == port; }

// The two helpers below are inferred: a package's group setter and the ports a control mask leaves free.
static inline void SetGroupId(FEPackage *package, signed char group) { package->groupId = group; }
static inline unsigned char OtherPorts(unsigned char mask) { return ~mask & 15; }
// Inferred inline setter; the index is a parameter.
static inline void SetQuadrantUsed(ShellManager *shell, int quadrant, int used) { shell->quadrantUsed[quadrant] = used; }

void ShellManager::DoCoopUnjoin(FEPackage *current, signed char controller) {
    unsigned long mask = current->controlMask;
    unsigned char port;
    if (controller == -1)
        port = GetPortNumFromControlMask(mask);
    else
        port = controller;
    bool top;
    if (IsCoopOnTopFromPortNum(port)) {
        SetQuadrantUsed(this, 0, 0);
        top = true;
    } else {
        quadrantUsed[1] = 0;
        top = false;
    }
    ResetCoopJoinInfoFromPortNum(port);
    unsigned char unjoining = mask;
    coopJoinBits &= ~unjoining;
    int players = GetNumCoopPlayers();
    if (players == 1) {
        FEList *list = &engine->packages;
        if (list) {
            unsigned long hash = FEHashUpper("MPWaitingJoin.fng");
            for (FEPackage *other = (FEPackage *)list->head; other; other = (FEPackage *)other->next) {
                if (other->hash == hash && other != current) {
                    current->controlMask = OtherPorts(other->controlMask);
                    SetGroupId(current, -1);
                    break;
                }
            }
        }
    } else if (players == 0) {
        FEList *list = &engine->packages;
        if (!list)
            return;
        unsigned long hash = FEHashUpper("MPJoin.fng");
        FEPackage *other = (FEPackage *)list->head;
        while (other && (other->hash != hash || other == current))
            other = (FEPackage *)other->next;
        if (!other) {
            hash = FEHashUpper("MPWaitingJoin.fng");
            other = (FEPackage *)list->head;
            while (other && (other->hash != hash || other == current))
                other = (FEPackage *)other->next;
        }
        if (other) {
            if (top) {
                current->controlMask = 0xaf;
                current->groupId = -1;
                other->controlMask = 0xb0;
                other->groupId = -1;
            } else {
                current->controlMask = 0xb0;
                current->groupId = -1;
                other->controlMask = 0xaf;
                other->groupId = -1;
            }
        }
    }
}

signed char ShellManager::GetDeviceIndexFromControlMask(unsigned long mask) {
    signed char index = mask >> 1;
    if (index == 4) index = 3;
    return index;
}
signed char ShellManager::GetPortNumFromControlMask(unsigned long mask) {
    return g_inputMgr.GetPortNum(GetDeviceIndexFromControlMask(mask));
}
void ShellManager::SetKeyboardString(const char *text) { strncpy(keyboardString, text, 17); }

void ShellManager::SetStartMPDataFromShell() {
    MPSetup()->flags &= ~0x40000000;
    MPSetup()->flags |= 0x08000000;
    g_GameSettings.profile->unknown_3201c[2] = 5;
    g_GameSettings.profile->unknown_3201c[0] = 2;
    g_GameFlow.startingMP = 1;
    if (mpPlayerCount) g_GameSettings.profile->unknown_321e5 = mpPlayerCount;
}

unsigned char ShellManager::GetNumCoopPlayers() {
    unsigned char count = 0;
    for (unsigned char i = 0; i <= 3; i++) count += (coopJoinBits >> i) & 1;
    return count;
}

signed char ShellManager::GetIndexPadLastPressedAccept() {
    return engine ? engine->lastAcceptPad : -1;
}

CShellMovieSettings::CShellMovieSettings() { Reset(); }
CShellMovieSettings::~CShellMovieSettings() {}
void CShellMovieSettings::Reset() {
    fontName[0] = 0;
    backName[0] = 0;
    for (int i = 0; i < 11; i++) {
        paths[0][i].movie[0] = 0;
        paths[0][i].text[0] = 0;
        paths[0][i].time[0] = 0;
        paths[1][i].movie[0] = 0;
        paths[1][i].text[0] = 0;
        paths[1][i].time[0] = 0;
        paths[2][i].movie[0] = 0;
        paths[2][i].text[0] = 0;
        paths[2][i].time[0] = 0;
        paths[3][i].movie[0] = 0;
        paths[3][i].text[0] = 0;
        paths[3][i].time[0] = 0;
    }
    demo.movie[0] = 0;
    demo.text[0] = 0;
    demo.time[0] = 0;
    loaded = 0;
}
void CShellMovieSettings::Load(CConfigFile &config) {
    char name[64];
    sprintf(name, "%s", "game");
    if (config.SetSection(name)) {
        config.AsString("movie_font", fontName, 64);
        config.AsString("movie_back", backName, 64);
        config.AsString("credits_movie", credits.movie, 64);
        config.AsString("credits_text", credits.text, 64);
        config.AsString("credits_time", credits.time, 64);
    }
    for (int i = 0; i <= 10; i++) LoadSection(config, i);
    loaded = 1;
}
void CShellMovieSettings::LoadSection(CConfigFile &config, int index) {
    char name[64];
    sprintf(name, "1_%d", index + 1);
    if (config.SetSection(name)) {
        {
            _ShellMoviePaths *p = &paths[0][index];
            config.AsString("historical_movie", p->movie, 64);
            config.AsString("historical_text", p->text, 64);
            config.AsString("historical_time", p->time, 64);
        }
        {
            _ShellMoviePaths *p = &paths[1][index];
            config.AsString("veteran_movie", p->movie, 64);
            config.AsString("veteran_text", p->text, 64);
            config.AsString("veteran_time", p->time, 64);
        }
        {
            _ShellMoviePaths *p = &paths[2][index];
            config.AsString("anim_movie", p->movie, 64);
            config.AsString("anim_text", p->text, 64);
            config.AsString("anim_time", p->time, 64);
        }
        {
            _ShellMoviePaths *p = &paths[3][index];
            config.AsString("letter_movie", p->movie, 64);
            config.AsString("letter_text", p->text, 64);
            config.AsString("letter_time", p->time, 64);
        }
    }
    sprintf(name, "1_16");
    if (config.SetSection(name)) {
        config.AsString("demo_movie", demo.movie, 64);
        config.AsString("demo_text", demo.text, 64);
        config.AsString("demo_time", demo.time, 64);
    }
}
_ShellMoviePaths *CShellMovieSettings::GetMoviePathsStruct(EMovieType type, int index) { int slot = index - 1;
    return &paths[type][slot]; }

// Stand-in for a function the original linker dropped: the pool ends with a 20.0 that nothing left in the game reads.
// What the function did is unknown.
float RemovedFunction() { return 20.0f; }
