// AI-assisted reconstruction from GR8E69 Moh3.cpp. See docs/GameLoop.md.
#include "GameSettings.h"
#include "MohLoader.h"
#include "BootCardHandle.h"
#include <dolphin/dvd.h>
#include <string.h>

extern const char *ELF_STUB_NAME;
void BuildLoadingScreenFileName(char *, int, bool, bool, bool, int, int, int);
extern "C" void VMQuit();
extern "C" void *DWI_allocalign(const char *, int, int, int);
int DVDSafeRead(DVDFileInfo *, void *, int, int);
void ShutdownCORE();

static void RestartGame() {
    char filename[80];
    SCoreGameSettings *settings = g_GameSettings.profile;
    BuildLoadingScreenFileName(filename, settings->saveData.levelWon, g_GameFlow.startingMP, false,
                              g_GameFlow.levelIsShell, settings->saveData.mission, settings->saveData.level,
                              settings->language);
    MohLoaderGc *loader = (MohLoaderGc *)MohLoader::Instance();
    strncpy(loader->loadingScreen, filename, 79);
    VMQuit();
    {
        CardHandle empty;
        g_hMemoryCard = empty;
    }
    DVDFileInfo file;
    DVDFastOpen(DVDConvertPathToEntrynum(ELF_STUB_NAME), &file);
    int size = (file.length + 31) & ~31;
    void *image = DWI_allocalign("STUB", size, 64, 1280);
    DVDSafeRead(&file, image, size, 0);
    DVDClose(&file);
    ShutdownCORE();
    loader->LoadModule(image, size);
}
