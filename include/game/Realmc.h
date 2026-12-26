// AI-assisted reconstruction of the memory-card library Realmc as its callers see it; see docs/Memory.md.
// Class, method and enumeration type names come from the symbol table, and the virtual slots from the class tables.
// Member names and enumerators are inferred from what the code does with them.
#ifndef GAME_REALMC_H
#define GAME_REALMC_H
namespace Realmc {
struct CardID {
    unsigned short slot;
    unsigned short type; // 1 selects the NGC sports BIOS file paths.
    CardID() : slot(0), type(0) {}
    CardID(unsigned short s, unsigned short t) { slot = s; type = t; }
};
extern CardID gDefaultCardID;

// The allocators the library uses: the first pair takes alignment and flags, the second also frees by size.
struct ConfigSettings {
    void *(*memAlloc)(const char *, int, int, int, int);
    void (*memFree)(void *);
    void *(*sizeAlloc)(const char *, int, int, int, int);
    void (*sizeFree)(void *, int);
    ConfigSettings() : memAlloc(0), memFree(0), sizeAlloc(0), sizeFree(0) {}
};

// An icon is a count of images, 1536 or 2048 bytes each by the flag at +0x28.
struct IconInfo {
    int count;
    char *data;    // +0x04
    int speeds[8]; // +0x08
    int compact;   // +0x28
    int animation; // +0x2c
    IconInfo() : count(0), data(0) {}
};
struct BannerInfo {
    int wide;   // Selects a 3584 byte banner in place of a 6144 byte one.
    char *data; // +0x04
    BannerInfo() : data(0) {}
};
struct FileInfo {
    const char *name;
    int size;                      // +0x04
    const unsigned short *label;   // +0x08; the file's name in messages.
    const char *title;             // +0x0c
    int titleLength;               // +0x10
    const char *comment;           // +0x14
    int commentLength;             // +0x18
    IconInfo *icon;                // +0x1c
    BannerInfo *banner;            // +0x20
    const unsigned short *text24;  // +0x24; further texts for the messages about this file.
    const unsigned short *text28;  // +0x28
    int unknown2c;
    FileInfo() : name(0), size(0), label(0), title(0), titleLength(0), comment(0), commentLength(0), icon(0), banner(0),
        text24(0), text28(0), unknown2c(0) {}
    const unsigned short *Label() const { return label; }
};
struct StartGameInfo : FileInfo {
    unsigned int requiredBlocks;   // +0x30
    CardID card;                   // +0x34
    int scanBoth;                  // +0x38
    const char *temporaryName;     // +0x3c
    unsigned int requiredFiles;    // +0x40
    unsigned int temporaryBlocks;  // +0x44
    int useTemporary;              // +0x48
    StartGameInfo() {
        requiredBlocks = 0;
        temporaryName = 0;
        requiredFiles = 0;
        temporaryBlocks = 0;
        useTemporary = 0;
        scanBoth = 0;
    }
};
// Copied as one record from a task to its message.
struct CardInfo {
    CardID card;
    int freeBlocks, freeFiles;
};

// The library hands callers an OpenFileDescriptor *. That it is the descriptors' base class is inferred: fileNo is set
// before the class table.
struct OpenFileDescriptor {
    int fileNo;
    OpenFileDescriptor() : fileNo(0) {}
};

enum FileOpenMode { FileOpenMode_None = 0, FileOpenMode_Read = 1, FileOpenMode_Create = 512 };
enum SeekFrom { SeekFrom_Start = 0, SeekFrom_Current = 1, SeekFrom_End = 2 };
enum FileAttribute { FileAttribute_None = 0 };
// What the game tells the library while a task runs.
enum UserMessage {
    UserMessage_None = 0,
    UserMessage_Written = 1,
    UserMessage_Read = 2,
    UserMessage_DataValid = 6,
    UserMessage_DataInvalid = 7,
    UserMessage_WarnChecking = 8, // The value turns the "checking card" warning on or off.
    UserMessage_EndTimer = 9,
    UserMessage_Option1 = 10,
    UserMessage_Option2 = 11,
    UserMessage_Option3 = 12,
    UserMessage_Option4 = 13
};

class Locale {
  public:
    const void *file;
    Locale();
    virtual ~Locale();
    void SetTrcFile(const void *);
    unsigned short *GetString(int, char *, ...);
    static int GetWstrLength(const wchar_t *);
};

// What a task reports.
class Message {
  public:
    struct DetailInfo { // The nested names are preserved by CMemoryCardGC::IsOurs.
        struct FileInfo {
            const char *name;
            unsigned int length, time;
            char company[2];
            char game[4];
        };
        int textID;                      // +0x08; the TRC message to show, with its text and up to four choices.
        unsigned short *text;            // +0x0c
        int optionCount;                 // +0x10
        int optionIDs[4];                // +0x14
        unsigned short *optionText[4];   // +0x24
        CardInfo cardInfo;               // +0x34
        FileInfo found;                  // +0x40
        OpenFileDescriptor *file;        // +0x54
        const char *fileName;            // +0x58
        int readBytes, writtenBytes;     // +0x5c
        unsigned char unknown5c[8];      // +0x64
    };
    int id;
    int result;
    DetailInfo details; // +0x08
    Locale *locale;     // +0x6c
    int args[8];        // +0x70; how many texts the message takes, then the texts.
    Message() { id = 0; result = 0; }
};

class BlockCalculator {
  public:
    virtual void Clear() = 0;
    virtual int GetResult() = 0;
    virtual void SetFileInfo(const CardID &, const FileInfo &) = 0;
    virtual ~BlockCalculator() {}
};

class BaseInterface {
  public:
    virtual int AddRef() = 0;
    virtual int Release() = 0;
    virtual void TrcStartGame(const StartGameInfo &) = 0;
    virtual void TrcCardExists(const CardID &) = 0;
    virtual void TrcGetCardInfo(const CardID &) = 0;
    virtual void TrcLoadFile(const CardID &, const FileInfo &) = 0;
    virtual void TrcSaveFile(const CardID &, const FileInfo &) = 0;
    virtual void TrcDeleteFile(const CardID &, const FileInfo &) = 0;
    virtual void TrcListFiles(const CardID &, const FileInfo &) = 0;
    virtual void CardExists(const CardID &) = 0;
    virtual void GetCardInfo(const CardID &) = 0;
    virtual void OpenFile(const CardID &, const FileInfo &, FileOpenMode) = 0;
    virtual void CloseFile(OpenFileDescriptor *) = 0;
    virtual void DeleteFile(const CardID &, const char *, const char *) = 0;
    virtual void Read(OpenFileDescriptor *, void *, int) = 0;
    virtual void Write(OpenFileDescriptor *, void *, int) = 0;
    virtual void Seek(OpenFileDescriptor *, int, SeekFrom) = 0;
    virtual void Flush(OpenFileDescriptor *) = 0;
    virtual void SetFileAttribute(const CardID &, const char *, const char *, FileAttribute) = 0;
    virtual void FindFile(const CardID &, const char *, const char *) = 0;
    virtual Message *GetMessage(int) = 0;
    virtual void SendMessage(UserMessage, int) = 0;
    virtual void SetTrcMessageFile(const void *) = 0;
    virtual int IsBusy() = 0;
    virtual wchar_t *GetCardName(const CardID &) = 0;
    virtual int GetBlockSize(const CardID &) = 0;
    virtual BlockCalculator *GetBlockCalculator() = 0;
    virtual ~BaseInterface() {}
};

void *AllocateMemSize(const char *, int, int, int, int);
void FreeMemSize(void *, int);

// BaseInterface's table ends at its destructor and InterfaceImp's has three more pure slots. That they are declared
// here, in the class CMCDevice and CreateInstance name, is inferred.
class Interface : public BaseInterface {
  public:
    static void *operator new(unsigned int size) { return AllocateMemSize(0, size, 0, 0, 0); }
    static void operator delete(void *p, unsigned int size) { FreeMemSize(p, size); }
    static Interface *CreateInstance(const ConfigSettings &);
    virtual void Mount(const CardID &) = 0;
    virtual void Unmount(const CardID &) = 0;
    virtual void ClearTask() = 0;
};
extern Interface *gInterface;
extern const char *ROOT_DIRECTORY_NAME, *FILENAME_ALL_FILES;
} // namespace Realmc
#endif
