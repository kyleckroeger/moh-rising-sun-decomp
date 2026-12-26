// AI-assisted reconstruction from GR8E69 toilet.cpp, with Medal of Honor: Frontline as a semantic reference: the level file
// loader. Names come from the symbol table; inferred ones are marked in Toilet.h and below. See docs/Loading.md.
#include "profile.h"
#include <map>
#include "DwiContainers.h"
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "GameObjects.h"
#include "Toilet.h"
#include "ToiletExtension.h"
#include "GameSettings.h"
#include "SoundManager.h"
#include <stdio.h>
#include <string.h>

extern "C" int ASYNCFILE_load(const char *name, int size);
extern "C" int ASYNCFILE_getstatus(int id);
extern "C" int ASYNCFILE_release(int id, char **buffer, int *done);
extern "C" bool FILE_exists(const char *name);
extern "C" void *FILE_loadz(const char *, int);
extern "C" int FILE_size(const char *);
extern "C" int FILE_sizez(const char *);
extern "C" void *FILE_loadbigheader(const char *, int);
extern "C" bool FILESYS_addbigsync(const char *, int, int, int *);
extern "C" bool FILESYS_delbigsync(int, int);
extern "C" void *BIG_locate(void *, const char *);
extern "C" void *BIG_locatez(void *, const char *);
extern "C" void *BIG_locateentry(void *, const char *, int, int *, int *);
extern "C" void *BIG_locateentryz(void *, const char *, int, int *, int *);
extern "C" int BIG_count(void *);
extern "C" int strcasecmp(const char *, const char *);
extern "C" int DVDConvertPathToEntrynum(const char *);
void DebugMsg(const char *, ...);
int IsSoundDisabled();
int SoundLoadBank(unsigned char *);
void LoadOneShotSoundMem(int, char *);
void InitLevelSoundModules(int, int);
void LoadLevelSoundModules(int, int);
extern int g_bInMultiplayerMode;
extern int g_bAudioIsDone;
extern char *VMStartLoc;
extern char *g_LanguageDir[];

void TLT_InitLang();
int TLT_Async_LoadSystem();
bool TLT_IsFileInRepository(char *);
void TLT_InsertFileInRepository(char *);
bool TLT_IsFileInMVDRepository(char *);
void TLT_InsertFileInMVDRepository(char *);

static int TLT_Load_Begin();
static int TLT_Load_StartRelo();
static int TLT_Load_WaitRelo();
static int TLT_Load_StartDebug();
static int TLT_Load_WaitDebug();
static int TLT_Load_StartAnimation();
static int TLT_Load_WaitAnimation();
static int TLT_Load_StartMVD();
static int TLT_Load_WaitMVD();
static int TLT_Load_StartSound();
static int TLT_Load_StartSoundBank();
static int TLT_Load_WaitSoundBank();
static int TLT_Load_SoundModules();
static int TLT_Load_StartLevel();
static int TLT_Load_WaitLevel();
static int TLT_Load_StartPause();
static int TLT_Load_WaitPause();
static int TLT_Load_InitContent();
static int TLT_Load_InitRepository();
static int TLT_Load_End();

typedef int (*ToiletLoadState)();
ToiletLoadState g_ToiletLoadStates[20] = {
    TLT_Load_Begin,
    TLT_Load_StartRelo,
    TLT_Load_WaitRelo,
    TLT_Load_StartDebug,
    TLT_Load_WaitDebug,
    TLT_Load_StartAnimation,
    TLT_Load_WaitAnimation,
    TLT_Load_StartMVD,
    TLT_Load_WaitMVD,
    TLT_Load_StartSound,
    TLT_Load_StartSoundBank,
    TLT_Load_WaitSoundBank,
    TLT_Load_SoundModules,
    TLT_Load_StartLevel,
    TLT_Load_WaitLevel,
    TLT_Load_StartPause,
    TLT_Load_WaitPause,
    TLT_Load_InitContent,
    TLT_Load_InitRepository,
    TLT_Load_End,
};
static const char *szTLT_LevelContentsFileName = "levelfile.lfc";
static const char *szTLT_PauseFileName = "data\\pausscrn\\pause.viv";
static const char *szTLT_MPPauseFileName = "data\\pausscrn\\mppause.viv";
static const char *szTLT_ShellFileName = "data\\shell\\shell.viv";
static const char *szTLT_LocGlobalFile = "data\\Localize\\Global.viv";
static const char *szTLT_PromptAliasFileName = "Global@prompts.als";
static const char *szTLT_PromptFileDir = "Global@";
static const char *szTLT_LevelBigFileName = "level.viv";
static const char *szTLT_CompartmentBigFileName = "comp.viv";
static const char *szTLT_AnimationBankFileName = "anim.bnk";
static const char *szTLT_MVDBigFileName = "mvd.viv";
static const char *szTLT_LevelRtcFileName = "symbols.rtc";
static int s_ignoreLoadFileNormalLocked = 0;
int MVDExists = 0;
Toilet g_toilet;
SystemFileEntry g_systemFileData[6];

inline void *operator new[](unsigned int size, const char *label) { return DWI_alloc(label, size, 1024); }

Toilet::Toilet() {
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

void TLT_Init(int mission, int stage) {
    g_toilet.mission = mission;
    g_toilet.stage = stage;
    TLT_InitLang();
    TLT_Async_LoadSystem();
}

void TLT_Async_Start() {
    g_toilet.asyncState = 0;
    g_toilet.asyncPercent = 0.0f;
    g_toilet.loadFileNormalLocked = 1;
}

int TLT_Async_Load() {
    int state = g_toilet.asyncState;
    int stateCount = 20;
    if (state >= stateCount)
        return 0;
    int advance = g_ToiletLoadStates[state]();
    g_toilet.asyncState = advance + state;
    int mission = g_toilet.mission;
    int extra = 2;
    if ((unsigned)(mission - 2) <= 2)
        extra = 1;
    g_toilet.asyncPercent = (float)(state + g_toilet.soundBankIndex) / (float)(extra + stateCount);
    return 1;
}

float TLT_Async_PercentComplete() {
    return g_toilet.asyncPercent;
}

const char *TLT_Async_CurrentFilename() {
    return g_toilet.asyncFilename;
}

void TLT_LoadFile_Async_Start(const char *name, int flags) {
    strcpy(g_toilet.asyncFilename, name);
    g_toilet.asyncRequest = ASYNCFILE_load(name, flags | 0x400);
}

bool TLT_LoadFile_Async_Load(char **buffer, int *size) {
    Toilet *toilet = &g_toilet;
    int status = ASYNCFILE_getstatus(toilet->asyncRequest);
    if (status == 1) {
        char *loaded;
        int loadedSize;
        status = ASYNCFILE_release(toilet->asyncRequest, &loaded, &loadedSize);
        toilet->asyncRequest = 0;
        if (buffer)
            *buffer = loaded;
        if (size)
            *size = loadedSize;
    } else {
        if (buffer)
            *buffer = 0;
        if (size)
            *size = 0;
    }
    return status != 1;
}

bool TLT_FileExists(const char *name) {
    if (*name)
        return FILE_exists(name);
    return false;
}

// TLT_Shutdown has an empty body.
void TLT_Shutdown() {}

void *TLT_GetPauseBigFile() {
    return g_toilet.pauseBigFile;
}

void *TLT_LoadFileFromSystemBigFile(const char *name, int *size) {
    int foundSize = 0;
    void *found = 0;
    for (int i = 0; i <= 5; i++) {
        if (strcmp(name, g_systemFileData[i].name) == 0) {
            found = g_systemFileData[i].data;
            foundSize = g_systemFileData[i].size;
            break;
        }
    }
    if (size)
        *size = foundSize;
    return found;
}

// Stand-ins: the linker removed two functions here. Their messages are left in .rodata; the names, parameters and bodies
// follow the function below. The member that held the debug file is a guess.
void *TLT_LoadFileFromDebugBigFile(const char *name, int *size) {
    void *file = TLT_LoadFileFromBigFile(g_toilet.bigFile120, name, size);
    if (!file)
        DebugMsg("!!!! File %s not found in debug bigfile\n", name);
    return file;
}

void *TLT_LoadFileFromPauseBigFile(const char *name, int *size) {
    void *file = TLT_LoadFileFromBigFile(g_toilet.pauseBigFile, name, size);
    if (!file)
        DebugMsg("!!!! File %s not found in pause bigfile\n", name);
    return file;
}

void *TLT_LoadFileFromLevelBigFile(const char *name, int *size) {
    void *file = TLT_LoadFileFromBigFile(g_toilet.levelBigFile, name, size);
    if (!file)
        DebugMsg("!!!! File %s not found in level bigfile\n", name);
    return file;
}

LevelFileContentsStruct_ *TLT_FindNextResourceByType(TLTResourceID type, LevelFileContentsStruct_ *previous) {
    if (previous >= g_toilet.contentsEnd)
        return 0;
    if (!previous)
        previous = g_toilet.contents;
    else
        previous++;
    for (LevelFileContentsStruct_ *entry = previous; entry < g_toilet.contentsEnd; entry++) {
        if (entry->type == type)
            return entry;
    }
    return 0;
}

LevelFileContentsStruct_ *TLT_FindNextResourceByTypeAndVal(TLTResourceID type, int field, int value,
                                                         LevelFileContentsStruct_ *) {
    // GR8E69 always begins with a null previous entry, ignoring argument four.
    LevelFileContentsStruct_ *entry = 0;
    do {
        entry = TLT_FindNextResourceByType(type, entry);
        if (entry) {
            if (entry->data[field]->value != value)
                continue;
            break;
        }
        return 0;
    } while (true);
    return entry;
}

void TLT_CloseFile(void *file) {
    if ((char *)file >= g_toilet.levelBigFile && (char *)file < g_toilet.levelBigFile + g_toilet.levelBigFileSize)
        return;
    if ((char *)file >= g_toilet.bigFile120 && (char *)file < g_toilet.bigFile120 + g_toilet.bigFile120Size)
        return;
    if ((char *)file >= g_toilet.pauseBigFile && (char *)file < g_toilet.pauseBigFile + g_toilet.pauseBigFileSize)
        return;
    DWI_free(file);
}

void GetCompartmentNameFromIndex(int index, char *name, int) {
    LevelFileContentsStruct_ *entry = TLT_FindNextResourceByTypeAndVal((TLTResourceID)0, 1, index, 0);
    if (!entry)
        name[0] = 0;
    else
        sprintf(name, "|%s", entry->data[0]->value);
}

void GetCompartmentCDBNameFromIndex(int index, char *name, int size) {
    GetCompartmentNameFromIndex(index * 3, name, size);
}

void GetCompartmentCPTNameFromIndex(int index, char *name, int size) {
    GetCompartmentNameFromIndex(index * 3 + 1, name, size);
}

void GetCompartmentRTCNameFromIndex(int index, char *name, int size) {
    GetCompartmentNameFromIndex(index * 3 + 2, name, size);
}

int GetVisualSizeFromIndex(int index) {
    char name[256];
    int offset, size;
    if (g_toilet.compartmentBigFile) {
        sprintf(name, "%d_%d_Art_c%d.cpt", g_toilet.mission, g_toilet.stage, index);
        if (BIG_locateentryz(g_toilet.compartmentBigFile, name, 0, &offset, &size))
            return size;
    }
    return -1;
}

int GetCollisionSizeFromIndex(int index) {
    char name[256];
    int offset, size;
    if (g_toilet.compartmentBigFile) {
        sprintf(name, "%d_%d_C_c%d.cdb", g_toilet.mission, g_toilet.stage, index);
        if (BIG_locateentryz(g_toilet.compartmentBigFile, name, 0, &offset, &size))
            return size;
    }
    return -1;
}

int GetRTCSizeFromIndex(int index) {
    char name[256];
    int offset, size;
    if (g_toilet.compartmentBigFile) {
        sprintf(name, "%d_%d_Art_c%d.rtc", g_toilet.mission, g_toilet.stage, index);
        if (BIG_locateentryz(g_toilet.compartmentBigFile, name, 0, &offset, &size))
            return size;
    }
    return -1;
}

void TLT_InitResourceType(void (*init)(LevelFileContentsStruct_ *), TLTResourceID type) {
    LevelFileContentsStruct_ *entry = TLT_FindNextResourceByType(type, 0);
    while (entry) {
        init(entry);
        entry = TLT_FindNextResourceByType(type, entry);
    }
}

void TLT_ForceLoadFileNormalLocked(bool ignore) {
    s_ignoreLoadFileNormalLocked = ignore;
}

void *TLT_LoadFileNormal(const char *name, int *size, int flags) {
    // The lock reports an unexpected synchronous load but still permits it.
    if (!s_ignoreLoadFileNormalLocked && g_toilet.loadFileNormalLocked)
        DebugMsg("TLT_LoadFileNormal is locked on %s\n", name);
    if (!name || !*name)
        return 0;
    char buffer[256];
    const char *colon = strchr(name, ':');
    if (!colon)
        colon = name;
    else
        ++colon;
    sprintf(buffer, "%s", colon);
    name = buffer;
    if (size)
        *size = FILE_sizez(name);
    return FILE_loadz(name, flags | 1024);
}

void *TLT_LoadFileFromBigFile(char *bigFile, const char *name, int *size) {
    void *file = 0;
    if (!bigFile)
        return 0;
    const char *base;
    int offset;
    if (!name)
        base = 0;
    else {
        const char *last = name - 1;
        for (int i = 0; name[i]; i++) {
            char c = name[i];
            if (c == '\\')
                last = name + i;
            if (c == '/')
                last = name + i;
        }
        base = last + 1;
    }
    if (BIG_locateentryz(bigFile, base, 0, &offset, size))
        file = BIG_locate(bigFile, base);
    return file;
}

void TLT_UnLoadLevelRelocationFile() {
    g_toilet.rtcFile.DeallocateArchiveBuffer();
}

void *TLT_LoadFromRepository(const char *name, int *size, bool *inRepository) {
    char *file = (char *)TLT_LoadFileFromLevelBigFile(name, size);
    *inRepository = false;
    if (file) {
        *inRepository = TLT_IsFileInRepository(file);
        if (!*inRepository)
            TLT_InsertFileInRepository(file);
    }
    return file;
}

bool TLT_IsFileInRepository(char *file) {
    return g_toilet.levelFiles.Find(file) != g_toilet.levelFiles.End();
}

void TLT_InsertFileInRepository(char *file) {
    g_toilet.levelFiles.Insert(file, file);
}

void *TLT_LoadFromMVDBigFile(const char *name, int *size, bool *inRepository) {
    int offset = 0;
    BIG_locateentryz(g_toilet.mvdBigFile, name, 0, &offset, size);
    char *file = (char *)BIG_locatez(g_toilet.mvdBigFile, name);
    *inRepository = false;
    if (file) {
        *inRepository = TLT_IsFileInMVDRepository(file);
        if (!*inRepository)
            TLT_InsertFileInMVDRepository(file);
    }
    return file;
}

bool TLT_IsFileInMVDRepository(char *file) {
    return g_toilet.mvdFiles.Find(file) != g_toilet.mvdFiles.End();
}

void TLT_InsertFileInMVDRepository(char *file) {
    g_toilet.mvdFiles.Insert(file, file);
}

char *TLT_GetRelocationTable(int key) {
    RelocationTable entry;
    // The wrapper supplies only the key and ignores the success flag.
    entry.key = key;
    g_toilet.rtcFile.GetRelocationTable(entry);
    return entry.data;
}

inline void TLT_FindExtData::Reset() {
    name[0] = 0;
    extension[0] = 0;
    index = 0;
    extensionLength = 0;
}
void TLT_FindExtData::SetExt(char *ext) {
    if (ext && ext[0]) {
        if (ext[0] == '.')
            strcpy(extension, ext);
        else
            sprintf(extension, ".%s", ext);
    } else {
        extension[0] = 0;
    }
    extensionLength = strlen(extension);
}

bool TLT_FindExtData::MatchExtension(const char *entry) {
    int length = strlen(entry);
    if (entry && length > extensionLength && strcasecmp(entry + (length - extensionLength), extension) == 0)
        return true;
    return false;
}

bool TLT_FindFirstExtension(TLT_FindExtData &data, char *ext) {
    data.Reset();
    if (ext && ext[0]) {
        data.SetExt(ext);
        return TLT_FindNextExtension(data);
    }
    return false;
}

bool TLT_FindNextExtension(TLT_FindExtData &data) {
    int count = BIG_count(g_toilet.levelBigFile);
    while (data.index < count) {
        const char *entry = (const char *)BIG_locateentry(g_toilet.levelBigFile, 0, data.index, 0, 0);
        data.index++;
        if (data.MatchExtension(entry)) {
            strcpy(data.name, entry);
            return true;
        }
    }
    return false;
}

// The delete call receives the handle returned by FILESYS_addbigsync.
int TLT_InitCompartment() {
    if (g_toilet.compartmentHandle)
        FILESYS_delbigsync(g_toilet.compartmentHandle, 100);
    char path[128];
    sprintf(path, "data\\%d\\%d_%d\\%s", g_toilet.mission, g_toilet.mission, g_toilet.stage, szTLT_CompartmentBigFileName);
    FILESYS_addbigsync(path, 1024, 100, &g_toilet.compartmentHandle);
    g_toilet.compartmentBigFile = FILE_loadbigheader(path, 1024);
    return 1;
}

bool TLT_IsCompartmentReady() {
    return g_toilet.compartmentBigFile != 0;
}

// The states of the asynchronous level load, each run by TLT_Async_Load. Each returns how far to advance.
static int TLT_Load_Begin() { return 1; }

static int TLT_Load_StartRelo() {
    char path[128];
    sprintf(path, "data\\%d\\%d_%d\\%s", g_toilet.mission, g_toilet.mission, g_toilet.stage, szTLT_LevelRtcFileName);
    TLT_LoadFile_Async_Start(path, 0);
    return 1;
}

static int TLT_Load_WaitRelo() {
    char *buffer = 0;
    int size = 0;
    if (!TLT_LoadFile_Async_Load(&buffer, &size)) {
        g_toilet.relocationBufferSize = size;
        g_toilet.relocationBuffer = buffer;
        g_toilet.rtcFile.SetArchiveBuffer(buffer, operator delete);
        g_toilet.rtcFile.Dearchive();
        return 1;
    }
    return 0;
}

static int TLT_Load_StartDebug() { return 1; }

static int TLT_Load_WaitDebug() { return 1; }

static int TLT_Load_StartLevel() {
    char path[128];
    sprintf(path, "data\\%d\\%d_%d\\%s", g_toilet.mission, g_toilet.mission, g_toilet.stage, szTLT_LevelBigFileName);
    TLT_LoadFile_Async_Start(path, 0);
    return 1;
}

static int TLT_Load_WaitLevel() {
    char *buffer;
    int size;
    if (!TLT_LoadFile_Async_Load(&buffer, &size)) {
        g_toilet.levelBigFile = buffer;
        g_toilet.levelBigFileSize = size;
        return 1;
    }
    return 0;
}

static int TLT_Load_StartPause() {
    char path[128];
    if (g_GameFlow.levelIsShell)
        sprintf(path, "%s", szTLT_ShellFileName);
    else
        sprintf(path, "%s", g_bInMultiplayerMode ? szTLT_MPPauseFileName : szTLT_PauseFileName);
    TLT_LoadFile_Async_Start(path, 0);
    return 1;
}

static int TLT_Load_WaitPause() {
    char *buffer;
    int size;
    if (!TLT_LoadFile_Async_Load(&buffer, &size)) {
        g_toilet.pauseBigFile = buffer;
        g_toilet.pauseBigFileSize = size;
        return 1;
    }
    return 0;
}

static int TLT_Load_StartAnimation() {
    char path[128];
    sprintf(path, "data\\%d\\%d_%d\\%s", g_toilet.mission, g_toilet.mission, g_toilet.stage, szTLT_AnimationBankFileName);
    TLT_LoadFile_Async_Start(path, 0);
    return 1;
}

static int TLT_Load_WaitAnimation() {
    char *buffer;
    int size;
    if (!TLT_LoadFile_Async_Load(&buffer, &size)) {
        g_toilet.animationBank = VMStartLoc;
        memcpy(VMStartLoc, buffer, size);
        operator delete(buffer);
        VMStartLoc += size + 32 - size % 32;
        g_toilet.animationBankSize = size;
        return 1;
    }
    return 0;
}

void *TLT_GetAnimationBank() { return g_toilet.animationBank; }

int TLT_GetAnimationBankSize() { return g_toilet.animationBankSize; }

static int TLT_Load_StartMVD() {
    char path[128];
    sprintf(path, "data/%d/%d_%d/%s", g_toilet.mission, g_toilet.mission, g_toilet.stage, szTLT_MVDBigFileName);
    if (DVDConvertPathToEntrynum(path) == -1)
        MVDExists = 0;
    else {
        MVDExists = 1;
        TLT_LoadFile_Async_Start(path, 0);
    }
    return 1;
}

static int TLT_Load_WaitMVD() {
    char *buffer;
    int size;
    if (!MVDExists)
        return 1;
    if (!TLT_LoadFile_Async_Load(&buffer, &size)) {
        g_toilet.mvdBigFile = VMStartLoc;
        memcpy(VMStartLoc, buffer, size);
        operator delete(buffer);
        g_toilet.mvdBigFileSize = size;
        return 1;
    }
    return 0;
}

char *TLT_Sound_GetCurrentPath() {
    static char name[256] = "";
    switch (g_toilet.soundBankIndex) {
    case 0:
    case 1:
        if (g_toilet.mission == 2 || g_toilet.mission == 4)
            strcpy(name, "data\\2\\2_1\\sound\\");
        else
            sprintf(name, "data\\%d\\%d_%d\\sound\\", g_toilet.mission, g_toilet.mission, g_toilet.stage);
        break;
    }
    return name;
}

char *TLT_Sound_GetCurrentAbk() {
    static char asyncName[64] = "";
    char *result = 0;
    switch (g_toilet.soundBankIndex) {
    case 0:
        if (g_toilet.mission == 2 || g_toilet.mission == 4)
            strcpy(asyncName, "21Scr.abk");
        else
            sprintf(asyncName, "%d%dScr.abk", g_toilet.mission, g_toilet.stage);
        result = asyncName;
        break;
    case 1:
        if (g_GameSettings.GetCurrentSavePointID()) {
            if (g_GameSettings.GetCurrentOneShotBankID() >= 0)
                sprintf(asyncName, "%d%dl%d.abk", g_toilet.mission, g_toilet.stage, g_GameSettings.GetCurrentOneShotBankID());
        } else
            sprintf(asyncName, "%d%dl1.abk", g_toilet.mission, g_toilet.stage);
        result = asyncName;
        break;
    }
    return result;
}

static int TLT_Load_StartSound() {
    if (IsSoundDisabled())
        return 1;
    g_toilet.soundBankIndex = 0;
    return 1;
}

static int TLT_Load_StartSoundBank() {
    char path[256];
    if (IsSoundDisabled())
        return 1;
    char *directory = TLT_Sound_GetCurrentPath();
    char *bank = TLT_Sound_GetCurrentAbk();
    sprintf(path, "%s%s", directory, bank);
    TLT_LoadFile_Async_Start(path, 128);
    return 1;
}

static int TLT_Load_WaitSoundBank() {
    char *buffer;
    int size;
    if (IsSoundDisabled())
        return 1;
    if (!TLT_LoadFile_Async_Load(&buffer, &size)) {
        if (TLT_Sound_GetCurrentAbk()) {
            if (g_toilet.soundBankIndex == 0)
                SoundLoadBank((unsigned char *)buffer);
            if (g_toilet.soundBankIndex == 1) {
                if (g_GameSettings.GetCurrentSavePointID()) {
                    if (g_GameSettings.GetCurrentOneShotBankID() >= 0)
                        LoadOneShotSoundMem(g_GameSettings.GetCurrentOneShotBankID(), buffer);
                } else
                    LoadOneShotSoundMem(1, buffer);
            }
            TLT_CloseFile(buffer);
        }
        g_toilet.soundBankIndex++;
        if (g_toilet.soundBankIndex > 0) {
            int mission = g_toilet.mission;
            if (mission >= 2 && mission <= 4)
                return 1;
        }
        if (g_toilet.soundBankIndex > 1)
            return 1;
        return -1;
    }
    return 0;
}

static int TLT_Load_SoundModules() {
    char path[128];
    InitLevelSoundModules(g_toilet.mission, g_toilet.stage);
    LoadLevelSoundModules(g_GameSettings.profile->saveData.mission, g_GameSettings.profile->saveData.level);
    sprintf(path, "data\\%d\\%d_%d\\", g_toilet.mission, g_toilet.mission, g_toilet.stage);
    g_SoundMan.SetLevelPath(path);
    g_bAudioIsDone = 1;
    return 1;
}

struct LevelContentsHeader {
    int version;                        // +0x00
    int checksum;                       // +0x04
    int entryCount;                     // +0x08
    LevelFileContentsStruct_ *entries;  // +0x0c; a file offset until rebased here.
};
static int TLT_Load_InitContent() {
    char name[256];
    int size;
    strcpy(name, szTLT_LevelContentsFileName);
    LevelContentsHeader *header = (LevelContentsHeader *)TLT_LoadFileFromLevelBigFile(name, &size);
    if (header->version != 2) {
        DebugMsg("Error: version check failed on level contents file\n");
        DebugMsg("       Engine is version %d.  File is version %d.\n", 2, header->version);
    }
    if (header->checksum != 0xa5658) {
        DebugMsg("Error: checksum failed on level contents file\n");
        DebugMsg("       Engine checksum = %d.  File checksum = %d.\n", 0xa5658, header->checksum);
        DebugMsg("Use Toilet to generate a new tltheader.h for the engine or get a new definition.crd and reprocess your level\n");
    }
    header->entries = (LevelFileContentsStruct_ *)((char *)header + (int)header->entries);
    g_toilet.contents = header->entries;
    g_toilet.contentCount = header->entryCount;
    for (int i = 0; i < header->entryCount; i++) {
        LevelFileContentsStruct_ *entry = &g_toilet.contents[i];
        entry->data = (TLTResourceEntry **)((char *)header + (int)entry->data);
        for (int j = 0; j < entry->count; j++) {
            entry->data[j] = (TLTResourceEntry *)((char *)header + (int)entry->data[j]);
            int type = entry->data[j]->unknown00;
            if (type == 0 || type == 4) {
                for (int k = 0; k < entry->data[j]->count; k++) {
                    int offset = entry->data[j]->values[k];
                    if (offset)
                        entry->data[j]->values[k] = (int)header + offset;
                }
            }
        }
    }
    g_toilet.contentsEnd = g_toilet.contents + header->entryCount;
    return 1;
}

namespace dwi {
static const unsigned int dwi_prime_list[27] = {
    53, 97, 193, 389, 769, 1543, 3079, 6151, 12289,
    24593, 49157, 98317, 196613, 393241, 786433, 1572869, 3145739, 6291469,
    12582917, 25165843, 50331653, 100663319, 201326611, 402653189, 805306457, 1610612741, 3221225473u,
};
}
static inline unsigned int NextPrime(unsigned int size) {
    const unsigned int *first = dwi::dwi_prime_list;
    const unsigned int *last = first + 27;
    for (; first != last; ++first) {
        unsigned int prime = *first;
        if (prime >= size)
            return prime;
    }
    return dwi::dwi_prime_list[26];
}
// Writes through the reference; the compiler then keeps it ordered against global loads.
static inline void SetKey(char *&key, char *value) {
    key = value;
}
inline void FileRepository::Init(unsigned int count) {
    capacity = count;
    entries = (Entry *)DWI_allocalign("source/tl/dwi_memory.h:56",
                                     (capacity + 2) * sizeof(Entry), 16, 1024) + 1;
    for (Entry *e = entries; e != entries + capacity; ++e)
        SetKey(e->key, (char *)-1);
    // The two sentinel entries sit just outside the usable interval.
    SetKey(entries[-1].key, (char *)-2);
    SetKey(entries[capacity].key, (char *)-2);
    used = 0;
}
static int TLT_Load_InitRepository() {
    int count = BIG_count(g_toilet.levelBigFile);
    g_toilet.levelFiles.Init(NextPrime(count + 1));
    if (!MVDExists)
        return 1;
    count = BIG_count(g_toilet.mvdBigFile);
    g_toilet.mvdFiles.Init(NextPrime(count + 1));
    return 1;
}

static int TLT_Load_End() { return 1; }
