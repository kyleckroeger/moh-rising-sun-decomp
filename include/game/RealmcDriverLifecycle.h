// Scoped construction/destruction views; see docs/research/card-support.md.
#ifndef GAME_REALMC_DRIVER_LIFECYCLE_H
#define GAME_REALMC_DRIVER_LIFECYCLE_H
#include "RealmcDeviceDriver.h"
namespace Realmc {
struct CardID {
    unsigned short slot, type;
    CardID() : slot(0), type(0) {}
};
struct ConfigSettings {
    void *(*memAlloc)(const char *, int, int, int, int);
    void (*memFree)(void *);
    void *(*sizeAlloc)(const char *, int, int, int, int);
    void (*sizeFree)(void *, int);
};
struct FileInfo {
    const char *name;
    int size, label;
    const char *title;
    int titleLength;
    const char *comment;
    int commentLength;
    void *icon, *banner;
    int text24, text28, unknown2c;
    FileInfo() : name(0), size(0), label(0), title(0), titleLength(0),
        comment(0), commentLength(0), icon(0), banner(0), text24(0), text28(0), unknown2c(0) {}
};
enum FileOpenMode { FileOpenMode_None = 0 };
// The library hands callers an OpenFileDescriptor *. That it is the descriptors' base
// class is inferred: fileNo is set before the class table, tag after the members.
struct OpenFileDescriptor {
    int fileNo;
    OpenFileDescriptor() : fileNo(0) {}
};
class CmnFileDescriptor : public OpenFileDescriptor {
public:
    int tag;
    CardID card;
    FileInfo info;
    FileOpenMode openMode;
    int inUse;
    virtual void Clear();
    virtual void Init(const CardID &, const FileInfo &, FileOpenMode);
    CmnFileDescriptor() {
        tag = 0x524d4306;
        Clear();
    }
};
class GcFileDescriptor : public CmnFileDescriptor {
public:
    unsigned char cardFile[20], stat[108];
    int position, offset, headerSize, dirty, status, needsRead, onCard;
    virtual void Clear();
    virtual void Init(const CardID &, const FileInfo &, FileOpenMode);
    GcFileDescriptor() { Clear(); }
};
class GCDriver : public DeviceDriver {
public:
    void *findInfo;
    GcFileDescriptor files[3];
    int sectorSize;
    const ConfigSettings *config;
    void *workArea, *buffer;
    CardID mountedCard;
    static int MEMCARD_SECTOR_SIZE, mMounted, mIsCardPresent;
    GCDriver(const ConfigSettings *);
    virtual ~GCDriver();
};
}
#endif
