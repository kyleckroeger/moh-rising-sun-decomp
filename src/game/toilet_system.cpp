// AI-assisted GR8E69 reconstruction. See docs/Loading.md#toilet.
#include "Toilet.h"
#include "GameSettings.h"
#include <stdio.h>
#include <string.h>

inline void *operator new(unsigned int, void *p) { return p; }

Toilet::Toilet() {
    new (rtcStorage) CRtcFile;
    // These stores address the singleton directly, even in the constructor.
    g_toilet.globalHandle = 0;
    g_toilet.languageHandle = 0;
    g_toilet.unknown140 = 0;
    for (int i = 5; i >= 0; --i)
        g_systemFileData[i].name = 0;
    stage = mission = -1;
    asyncState = 0;
    levelBigFile = 0;
    levelBigFileSize = 0;
    bigFile120Size = pauseBigFileSize = 0;
    compartmentBigFile = 0;
    compartmentHandle = 0;
    contents = 0;
    contentCount = 0;
    contentsEnd = 0;
    soundBankIndex = 0;
    loadFileNormalLocked = 0;
    mvdBigFile = 0;
    mvdBigFileSize = 0;
}

void TLT_LoadFileNormal_UnLock() {
    g_toilet.loadFileNormalLocked = 0;
}

// A single return in the GameCube image.
void TLT_Async_StartSystem() {}

extern char *szTLT_LocGlobalFile;
extern "C" bool FILESYS_addbigsync(const char *, int, int, int *);
extern "C" int strcasecmp(const char *, const char *);
extern "C" void *FILE_loadz(const char *, int);
extern "C" int FILE_size(const char *);

int TLT_Async_LoadSystem() {
    Toilet &toilet = g_toilet;
    if (!toilet.globalHandle)
        FILESYS_addbigsync(szTLT_LocGlobalFile, 0, 100, &toilet.globalHandle);
    if (!toilet.languageHandle) {
        char path[256];
        sprintf(path, "data\\Localize\\%d.viv", g_GameSettings.profile->saveData.mission);
        FILESYS_addbigsync(path, 0, 100, &toilet.languageHandle);
    }
    for (int i = 0; i <= 5; ++i) {
        char *name = g_systemFileData[i].name;
        if (name && !g_systemFileData[i].data && strcasecmp(name, "none") != 0) {
            void *data = FILE_loadz(name, 1024);
            if (data) {
                int size = FILE_size(name);
                g_systemFileData[i].data = data;
                g_systemFileData[i].size = size;
            }
        }
    }
    return 0;
}

extern char *g_LanguageDir[];
extern char *szTLT_PromptFileDir;
extern char *szTLT_PromptAliasFileName;
extern "C" int DWI_free(void *);
extern "C" void *DWI_alloc(const char *, int, int);

inline void *operator new[](unsigned int size, const char *label) {
    return DWI_alloc(label, size, 1024);
}

void TLT_InitLang() {
    int language = g_GameSettings.profile->language;
    for (int i = 0; i <= 5; ++i) {
        char path[256];
        char level[64];
        memset(path, 0, sizeof(path));
        if (i == 0 || i == 1) {
            strcpy(path, szTLT_PromptFileDir);
            strcat(path, g_LanguageDir[language]);
            strcat(path, "@");
            strcat(path, "prompts");
        } else if (i == 3 || i == 4) {
            SSaveData &save = g_GameSettings.profile->saveData;
            sprintf(level, "%d%s%s%s%d_%d", save.mission, "@", g_LanguageDir[language], "@", save.mission, save.level);
            strcat(path, level);
        } else if (i == 2) {
            strcpy(path, szTLT_PromptAliasFileName);
        } else if (i == 5) {
            SSaveData &save = g_GameSettings.profile->saveData;
            sprintf(level, "%d%s%d_%d", save.mission, "@", save.mission, save.level);
            strcat(path, level);
        }
        if (i == 0 || i == 3)
            strcat(path, ".off");
        else if (i == 1 || i == 4)
            strcat(path, ".str");
        else if (i == 5)
            strcat(path, ".als");
        else if (i != 2) {
            char message[256];
            memset(message, 0, sizeof(message));
            sprintf(message, "Unknown system file type %d.", i);
        }
        if (!g_systemFileData[i].name || strcmp(g_systemFileData[i].name, path) != 0) {
            if (g_systemFileData[i].data) {
                DWI_free(g_systemFileData[i].data);
                g_systemFileData[i].data = 0;
                g_systemFileData[i].size = 0;
            }
            if (g_systemFileData[i].name) {
                delete[] g_systemFileData[i].name;
                g_systemFileData[i].name = 0;
            }
            g_systemFileData[i].name = new ("source/system/toilet.cpp:519") char[256];
            strcpy(g_systemFileData[i].name, path);
            g_systemFileData[i].data = 0;
            g_systemFileData[i].size = 0;
        }
    }
}
