// shellLoader.cpp: the shell's sprites and fonts, loaded from the pause big file and kept by name.
// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "profile.h"
#include <map>
#include "FEngStandard.h"
#include "ShellLoaderMaps.h"
#include "FengInterface.h"
#include "DwiNew.h"
#include "Screen.h"

char *TLT_GetPauseBigFile();
char *TLT_LoadFileFromBigFile(char *, const char *, int *);

ShellLoader::ShellLoader() { bigFile = 0; }
ShellLoader::~ShellLoader() { Shutdown(); }

int ShellLoader::Startup() {
    bigFile = TLT_GetPauseBigFile();
    return 0;
}

int ShellLoader::Shutdown() {
    ShellFontMap::iterator font = fonts.begin();
    ShellFontMap::iterator fontEnd = fonts.end();
    for (; font != fontEnd; ++font)
        delete font->second;
    ShellSpriteMap::iterator sprite = sprites.begin();
    ShellSpriteMap::iterator spriteEnd = sprites.end();
    for (; sprite != spriteEnd; ++sprite)
        delete sprite->second;
    fonts.clear();
    sprites.clear();
    return 0;
}

void ShellLoader::Process() {}

int ShellLoader::LoadResources(FEPackage *, long count, FEResourceRequest *requests) {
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

int ShellLoader::UnloadResources(FEPackage *, long, FEResourceRequest *) { return 1; }

int ShellLoader::LoadPackage(const char *name, unsigned char **data, bool &owned) {
    *data = (unsigned char *)TLT_LoadFileFromBigFile(bigFile, name, 0);
    owned = false;
    // GetPackageData passes the pointer bits back through its integer result.
    return (int)*data;
}

void ShellLoader::ReplaceFilenameExtension(char *name, char *extension) {
    char *dot = strchr(name, '.');
    if (dot) {
        *dot = 0;
    }
    sprintf(name, "%s.%s", name, extension);
}

int ShellLoader::LoadTexture(FEResourceRequest *request, char *file) {
    ReplaceFilenameExtension(file, "gsh");
    ShellSpriteMap::iterator found = sprites.find(file);
    if (found == sprites.end()) {
        char *data = TLT_LoadFileFromBigFile(bigFile, file, 0);
        CSprite *asset = new ("source/UserInterface/shellLoader.cpp:181") CSprite((ShapeFile *)data);
        request->handle = asset;
        request->data = 0;
        sprites[file] = asset;
    } else {
        request->handle = found->second;
        request->data = 0;
    }
    return 1;
}

// The extra data word is a flag on both cache paths, keyed by video mode and the eight-byte prefix.
int ShellLoader::LoadFont(FEResourceRequest *request, char *file) {
    ReplaceFilenameExtension(file, "gfn");
    ShellFontMap::iterator found = fonts.find(file);
    if (found == fonts.end()) {
        char *data = TLT_LoadFileFromBigFile(bigFile, file, 0);
        CFont *asset = new ("source/UserInterface/shellLoader.cpp:216") CFont(data);
        request->handle = asset;
        if (CScreen::m_sVideoMode == 1)
            request->data = (void *)(strncmp(file, "FEFont12", 8) == 0);
        else
            request->data = 0;
        fonts[file] = asset;
    } else {
        request->handle = found->second;
        if (CScreen::m_sVideoMode == 1)
            request->data = (void *)(strncmp(file, "FEFont12", 8) == 0);
        else
            request->data = 0;
    }
    return 1;
}
