// AI-assisted reconstruction of the memory-card library Realmc: its GameCube driver and the block calculator; see docs/Memory.md.
// Class, method and static member names come from the symbol table. Member names and enumerators are inferred.
#ifndef GAME_REALMC_GC_DRIVER_H
#define GAME_REALMC_GC_DRIVER_H
#include "RealmcInterfaceImp.h"
// Declarations and result codes as in the Dolphin SDK's card.h, whose headers do not build under ProDG here.
extern "C" {
typedef void (*CARDCallback)(long chan, long result);
long CARDProbeEx(long chan, long *memSize, long *sectorSize);
long CARDMount(long chan, void *workArea, CARDCallback detachCallback);
long CARDUnmount(long chan);
long CARDCheck(long chan);
long CARDGetSectorSize(long chan, unsigned int *size);
long CARDOpen(long chan, const char *name, void *file);
long CARDFastOpen(long chan, long fileNo, void *file);
long CARDWrite(void *file, const void *buffer, long length, long offset);
long CARDRead(void *file, void *buffer, long length, long offset);
long CARDClose(void *file);
long CARDFreeBlocks(long chan, long *bytes, long *files);
long CARDCreate(long chan, const char *name, unsigned int size, void *file);
long CARDSetStatus(long chan, long fileNo, void *stat);
long CARDFastDelete(long chan, long fileNo);
long CARDDelete(long chan, const char *name);
long CARDRename(long chan, const char *oldName, const char *newName);
long CARDFormat(long chan);
long CARDGetStatus(long chan, long fileNo, void *stat);
long CARDSetAttributes(long chan, long fileNo, unsigned char attributes);
void CARDInit();
}
enum {
    CARD_RESULT_READY = 0,
    CARD_RESULT_BUSY = -1,
    CARD_RESULT_WRONGDEVICE = -2,
    CARD_RESULT_NOCARD = -3,
    CARD_RESULT_NOFILE = -4,
    CARD_RESULT_IOERROR = -5,
    CARD_RESULT_BROKEN = -6,
    CARD_RESULT_EXIST = -7,
    CARD_RESULT_NOENT = -8,
    CARD_RESULT_INSSPACE = -9,
    CARD_RESULT_NOPERM = -10,
    CARD_RESULT_LIMIT = -11,
    CARD_RESULT_NAMETOOLONG = -12,
    CARD_RESULT_ENCODING = -13,
    CARD_RESULT_CANCELED = -14,
    CARD_RESULT_FATAL_ERROR = -128
};
#define CARDSetBannerFormat(stat, f) ((stat)->bannerFormat = (unsigned char)(((stat)->bannerFormat & ~3) | (f)))
#define CARDSetIconAnim(stat, f) ((stat)->bannerFormat = (unsigned char)(((stat)->bannerFormat & ~4) | (f)))
#define CARDSetIconFormat(stat, n, f) \
    ((stat)->iconFormat = (unsigned short)(((stat)->iconFormat & ~(3 << (2 * (n)))) | ((f) << (2 * (n)))))
#define CARDSetIconSpeed(stat, n, f) \
    ((stat)->iconSpeed = (unsigned short)(((stat)->iconSpeed & ~(3 << (2 * (n)))) | ((f) << (2 * (n)))))
namespace Realmc {
// Layouts as in the Dolphin SDK's card.h: the open file record and the directory status.
struct CARDFileInfoView {
    int chan;
    int fileNo; // +0x04
    unsigned char unknown_08[20 - 8];
};
struct CARDStatView {
    char fileName[32];
    unsigned int length; // +0x20
    unsigned int time;   // +0x24
    unsigned char gameName[4];
    unsigned char company[2];
    unsigned char bannerFormat; // +0x2e
    unsigned char unknown_2f;
    unsigned int iconAddr;      // +0x30
    unsigned short iconFormat;  // +0x34
    unsigned short iconSpeed;   // +0x36
    unsigned int commentAddr;   // +0x38
    unsigned char unknown_3c[0x6c - 0x3c];
};

class CmnFileDescriptor : public OpenFileDescriptor {
  public:
    int tag;               // +0x04
    CardID card;           // +0x08
    FileInfo info;         // +0x0c
    FileOpenMode openMode; // +0x3c
    int inUse;             // +0x40
    CmnFileDescriptor() {
        tag = 0x524d4306;
        Clear();
    }
    virtual void Clear() {
        memset(&info, 0, sizeof(info));
        openMode = FileOpenMode_Read;
        inUse = 0;
    }
    virtual void Init(const CardID &id, const FileInfo &file, FileOpenMode mode) {
        card = id;
        info = file;
        openMode = mode;
        inUse = 0;
    }
};
class GcFileDescriptor : public CmnFileDescriptor {
  public:
    CARDFileInfoView cardFile; // +0x48
    CARDStatView stat;         // +0x5c
    int position;   // +0xc8; bytes held in the driver's sector buffer.
    int offset;     // +0xcc
    int headerSize; // +0xd0
    int dirty;      // +0xd4
    int status;     // +0xd8; sports BIOS paths keep a mapped result here.
    int needsRead;  // +0xdc
    int onCard;     // +0xe0; clear means the sports BIOS path.
    GcFileDescriptor() { Clear(); }
    virtual void Clear() {
        CmnFileDescriptor::Clear();
        fileNo = 0;
        memset(&cardFile, 0, sizeof(cardFile));
        position = 0;
        offset = 0;
        dirty = 0;
        headerSize = 0;
        onCard = 0;
        status = 0;
        needsRead = 1;
    }
    virtual void Init(const CardID &id, const FileInfo &file, FileOpenMode mode) {
        Clear();
        CmnFileDescriptor::Init(id, file, mode);
    }
};
// The driver's place in the directory and the file it last found there.
struct FindInfoStruct {
    CardID card;
    const char *name;     // +0x04
    unsigned int length;  // +0x08
    unsigned int time;    // +0x0c
    int index;            // +0x10
    char game[4];         // +0x14
    char company[2];      // +0x18
    FindInfoStruct() { Clear(); }
    void Clear() {
        name = 0;
        length = 0;
        time = 0;
        index = 0;
        memset(game, 0, sizeof(game));
        memset(company, 0, sizeof(company));
    }
};

class DeviceDriver {
  public:
    static void *operator new(unsigned int size) { return AllocateMemSize(0, size, 0, 0, 0); }
    static void operator delete(void *p, unsigned int size) { FreeMemSize(p, size); }
    virtual ~DeviceDriver() {}
};
class GCDriver : public DeviceDriver {
  public:
    FindInfoStruct *findInfo;     // +0x04; current directory enumeration record.
    GcFileDescriptor files[3];    // +0x08
    int sectorSize;               // +0x2b4
    const ConfigSettings *config; // +0x2b8
    void *workArea;               // +0x2bc
    void *buffer;                 // +0x2c0
    CardID mountedCard;           // +0x2c4
    static int MEMCARD_SECTOR_SIZE;
    static int mMounted;
    static int mIsCardPresent;
    GCDriver(const ConfigSettings *);
    virtual ~GCDriver();
    int ConvertCardResult(int);
    GcFileDescriptor *FindFreeFileDescriptor();
    GcFileDescriptor *ConvertFileHandleToDescriptor(OpenFileDescriptor *);
    int CardExists(const CardID &);
    int GetFileBlocks(const CardID &, const FileInfo *, unsigned int *);
    int GetSectorSize(const CardID &);
    static void CardRemovalCallback(long, long);
    int Mount(const CardID &);
    int Unmount(const CardID &);
    int GetBannerSize(const FileInfo *);
    int GetIconSize(const FileInfo *);
    int WriteHeaderData(GcFileDescriptor *);
    int WriteFile(OpenFileDescriptor *, void *, int, int *);
    int NGCSportsBioWrite(GcFileDescriptor *, void *, int, int *);
    int NGCSportsBioRead(GcFileDescriptor *, void *, int, int *);
    int NGCSportsBioSeek(GcFileDescriptor *, int, SeekFrom);
    int NGCSportsBioClose(GcFileDescriptor *);
    int FlushWriteBuffer(OpenFileDescriptor *);
    int SetHeaderInfo(GcFileDescriptor *);
    int CloseFile(OpenFileDescriptor *);
    int DeleteFile(const CardID &, const FileInfo *);
    int RenameFile(const CardID &, const FileInfo *, const char *);
    int FormatCard(const CardID &);
    int IsCardPresent();
    int Seek(OpenFileDescriptor *, int, SeekFrom);
    int SetAttributes(CardID, char *, FileAttribute);
    int FindFileNumber(char *, int *);
    int GetOpenFileSize(OpenFileDescriptor *);
    int GetFreeCardSpace(const CardID &, int *, int *);
    int ReadFile(OpenFileDescriptor *, void *, int, int *);
    int NGCSportsBioCreate(GcFileDescriptor *);
    int OpenFile(const CardID &, const FileInfo *, FileOpenMode, OpenFileDescriptor **);
    int VerifyHeaderChecksum(GcFileDescriptor *);
    int FindFirst(const CardID &, FindInfoStruct *);
    int FindNext();
};

class BlockCalculatorImp : public BlockCalculator {
  public:
    GCDriver *driver;   // +0x04
    int blocks, files;  // +0x08
    unsigned int limit; // +0x10
    int hasInfo;        // +0x14
    BlockCalculatorImp();
    void Init(GCDriver *, unsigned int);
    virtual void Clear();
    virtual ~BlockCalculatorImp() {}
    virtual int GetResult() { return blocks; }
    virtual void SetFileInfo(const CardID &, const FileInfo &);
};
} // namespace Realmc
#endif
