#ifndef GAME_TOILET_H
#define GAME_TOILET_H

// Toilet is the game's file loader. The class, function and global names come from the symbol
// table. Members are inferred from how the reconstructed loader functions use them, and only the
// members those functions reach are named.
enum TLTResourceID { TLTResourceUnknown = 0, ProceduralRecipe = 18, MeshRecipe = 19 };

struct TLTResourceEntry {
    int unknown00;
    int count;  // +0x04: value records, for a table of names.
    int values[0]; // +0x08: `count` records; extent is not established here.
    union { int value; float scalar; const char *text; };
};

// A level-contents entry: 12 bytes, a type and a table of value records.
struct LevelFileContentsStruct_ {
    TLTResourceID type;
    int count;              // +0x04: records in the table.
    TLTResourceEntry **data; // +0x08
};

struct RelocationTable {
    int key;
    char *data; // +0x04, rebased by Dearchive
    int unknown08;
    bool operator<(const RelocationTable &other) const { return key < other.key; }
};

struct RtcArchive {
    unsigned char unknown00[0x0c];
    int fileSize;             // +0x0c
    int entryCount;           // +0x10
    int unknown14;
    // Entries follow at +0x18.
    RelocationTable entries[0];
    RelocationTable &Entry(int i) { return entries[i]; }
};

class CRtcFile {
public:
    CRtcFile() {
        archive = 0;
        dearchived = 0;
        needsDearchive = 0;
        freeFunction = 0;
    }
    // Inferred from the copy in CWorldObject::StartLoadingCompartment, which clears the archive pointer.
    CRtcFile(const CRtcFile &other)
        : archive(0), dearchived(other.dearchived), needsDearchive(other.needsDearchive), freeFunction(other.freeFunction) {}
    ~CRtcFile();
    void SetArchiveBuffer(char *buffer, void (*freeFunction)(void *));
    void DeallocateArchiveBuffer();
    void Dearchive();
    int GetFileSize() const;
    bool GetRelocationTable(RelocationTable &) const;

    RtcArchive *archive;          // +0x00
    int dearchived;               // +0x04
    int needsDearchive;           // +0x08
    void (*freeFunction)(void *); // +0x0c
};

struct SystemFileEntry {
    char *name;
    void *data;
    int size;
};
extern SystemFileEntry g_systemFileData[6];

// Open-addressed tables over file addresses in the level and MVD archives.
struct FileRepository {
    struct Entry {
        char *key;
        char *value;
    };
    struct Iterator {
        Entry *entry;
        Iterator(const Iterator &other) : entry(other.entry) {}
        Iterator(Entry *e) : entry(e) {}
        bool operator!=(const Iterator &other) const { return entry != other.entry; }
    };
    Entry *entries;
    unsigned int capacity;
    int used;

    FileRepository() {
        entries = 0;
        capacity = 0;
        used = 0;
    }
    void Init(unsigned int count);

    Iterator End() const { return entries + capacity; }
    Entry *Next(Entry *e) const {
        ++e;
        if (e == entries + capacity)
            e = entries;
        return e;
    }

    // Only the first empty slot stops a failed search. The archive count
    // plus one determines the requested capacity during initialization.
    Iterator Find(char *key) const {
        if (used == 0)
            return End();
        Entry *e = entries + (unsigned int)key % capacity;
        for (; e->key != (char *)-1; e = Next(e)) {
            if (e->key == key)
                return e;
        }
        return End();
    }

    Iterator Insert(char *key, char *value) {
        Entry *e = entries + (unsigned int)key % capacity;
        while (e->key != (char *)-1) {
            e = Next(e);
        }
        e->key = key;
        e->value = value;
        ++used;
        return e;
    }
};

class Toilet {
public:
    Toilet();
    int mission;                           // +0x000
    int stage;                             // +0x004
    int asyncState;                        // +0x008
    float asyncPercent;                    // +0x00c
    int loadFileNormalLocked;              // +0x010
    int asyncRequest;                      // +0x014
    char asyncFilename[0x100];             // +0x018
    char *levelBigFile;                    // +0x118
    int levelBigFileSize;                  // +0x11c
    char *bigFile120;                      // +0x120
    int bigFile120Size;                    // +0x124
    char *pauseBigFile;                    // +0x128
    int pauseBigFileSize;                  // +0x12c
    void *compartmentBigFile;              // +0x130
    int compartmentHandle;                 // +0x134
    int globalHandle;                      // +0x138
    int languageHandle;                    // +0x13c
    int unknown140;
    char *animationBank;                   // +0x144
    int animationBankSize;                 // +0x148
    void *mvdBigFile;                      // +0x14c
    int mvdBigFileSize;                    // +0x150
    char *relocationBuffer;                // +0x154
    int relocationBufferSize;              // +0x158
    unsigned char unknown15c[0x160 - 0x15c];
    LevelFileContentsStruct_ *contents;    // +0x160
    LevelFileContentsStruct_ *contentsEnd; // +0x164
    int contentCount;                      // +0x168
    FileRepository levelFiles;             // +0x16c
    FileRepository mvdFiles;               // +0x178
    CRtcFile rtcFile;                      // +0x184; TLT_UnLoadLevelRelocationFile releases it.
    int soundBankIndex;                    // +0x194; also added to the state for the progress percentage.
};
typedef char ToiletSizeCheck[sizeof(Toilet) == 0x198 ? 1 : -1];
extern Toilet g_toilet;

class TLT_FindExtData;
// All in toilet.cpp.
LevelFileContentsStruct_ *TLT_FindNextResourceByType(TLTResourceID, LevelFileContentsStruct_ *);
LevelFileContentsStruct_ *TLT_FindNextResourceByTypeAndVal(TLTResourceID, int, int, LevelFileContentsStruct_ *);
void *TLT_LoadFileFromBigFile(char *, const char *, int *);
void *TLT_LoadFileFromLevelBigFile(const char *, int *);
void TLT_LoadFileNormal_UnLock();
void TLT_Async_StartSystem();
int TLT_Async_LoadSystem();
void TLT_InitLang();
void TLT_Init(int, int);
void TLT_Async_Start();
int TLT_Async_Load();
float TLT_Async_PercentComplete();
const char *TLT_Async_CurrentFilename();
void TLT_LoadFile_Async_Start(const char *, int);
bool TLT_LoadFile_Async_Load(char **, int *);
bool TLT_FileExists(const char *);
void TLT_Shutdown();
void *TLT_GetPauseBigFile();
void *TLT_LoadFileFromSystemBigFile(const char *, int *);
void *TLT_LoadFileFromDebugBigFile(const char *, int *);
void *TLT_LoadFileFromPauseBigFile(const char *, int *);
void TLT_CloseFile(void *);
void TLT_InitResourceType(void (*)(LevelFileContentsStruct_ *), TLTResourceID);
void TLT_ForceLoadFileNormalLocked(bool);
void *TLT_LoadFileNormal(const char *, int *, int);
void TLT_UnLoadLevelRelocationFile();
void *TLT_LoadFromRepository(const char *, int *, bool *);
bool TLT_IsFileInRepository(char *);
void TLT_InsertFileInRepository(char *);
void *TLT_LoadFromMVDBigFile(const char *, int *, bool *);
bool TLT_IsFileInMVDRepository(char *);
void TLT_InsertFileInMVDRepository(char *);
char *TLT_GetRelocationTable(int);
bool TLT_FindFirstExtension(TLT_FindExtData &, char *);
bool TLT_FindNextExtension(TLT_FindExtData &);
int TLT_InitCompartment();
bool TLT_IsCompartmentReady();
void *TLT_GetAnimationBank();
int TLT_GetAnimationBankSize();
char *TLT_Sound_GetCurrentPath();
char *TLT_Sound_GetCurrentAbk();
void GetCompartmentNameFromIndex(int, char *, int);

#endif
