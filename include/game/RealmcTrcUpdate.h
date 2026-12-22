// AI-assisted scoped views for the TRC state machines in gc_interface.cpp.
// Member/helper names are inferred; see docs/research/card-trc.md.
#ifndef GAME_REALMC_TRC_UPDATE_H
#define GAME_REALMC_TRC_UPDATE_H
#include "RealmcDriver.h"
extern "C" int strcmp(const char *, const char *);
namespace Realmc {
class Task;
class TaskManager {
public:
    unsigned char unknown00[0x4c];
    virtual void StartTask(Task *);
    virtual void EndTask(Task *);
};
class Task {
public:
    TaskManager *manager;
    int id, state, step;
    virtual void Init(bool);
    void Next(int value) { state = value; step = 0; }
    void End() { manager->EndTask(this); }
};
class GcTask : public Task {
public:
    CardID card;
    int result, enable;
    // Inferred helper: every nested task clears these before its own fields are set.
    void Reset(int notify) {
        card.slot = 0;
        result = 27;
        enable = notify;
        state = 0;
    }
};
class TaskTrc : public GcTask {
public:
    int unknown20, mounted, opened;
};
// The driver header exposes the first 36 bytes; task records copy all 48.
struct FullFileInfo : FileInfo {
    int text24, text28, unknown2c;
    int Label() const { return *(const int *)unknown_08; }
};
// Copied as one record from the task to the message.
struct CardInfo {
    CardID card;
    int freeBytes, freeFiles;
};
class TaskTrcCardInfo : public TaskTrc {
public:
    CardInfo cardInfo;
};
class TaskTrcFile : public TaskTrc {
public:
    FullFileInfo info;
};
class TaskTrcStart : public TaskTrcFile {
public:
    unsigned int requiredBlocks;
    int unknown60, scanBoth;
    const char *temporaryName;
    unsigned int requiredFiles, temporaryBlocks;
    int useTemporary, finalResult;
};
class TaskTrcLoad : public TaskTrcFile {
public:
    int unknown5c, driverResult;
    OpenFileDescriptor *Handle() const { return (OpenFileDescriptor *)unknown20; }
};
class TaskTrcSave : public TaskTrcFile {
public:
    int unknown5c, unknown60;
    OpenFileDescriptor *handle;
    int unknown68;
    const char *originalName;
    int driverResult, choice, fileCount, unknown7c;
};
class TaskTrcDelete : public TaskTrcFile {
public:
    int unknown5c, driverResult, choice;
};
class TaskTrcMount : public TaskTrc {
public:
    int choice, formatResult, parentID, keepMounted, removed;
    void Start(const CardID &value, int parent) {
        Reset(0);
        card = value; choice = 0; keepMounted = 0;
        parentID = parent; formatResult = 15; removed = 0;
        manager->StartTask(this);
    }
};
class TaskTrcMountOperation : public TaskTrc {
public:
    int choice, parentID, driverResult, foundCard, wrongDevice, success, ioError;
    void Start(const CardID &value, int parent) {
        Reset(0);
        card = value; choice = 0; mounted = 0;
        parentID = parent; driverResult = 16;
        foundCard = 0; wrongDevice = 0; success = 0; ioError = 0;
        manager->StartTask(this);
    }
};
struct MessageDetail {
    int message;
    unsigned char unknown04[0x2c - 4];
    CardInfo cardInfo;
    const char *foundName;
    unsigned int foundSize;
    unsigned char unknown40[0x4c - 0x40];
    OpenFileDescriptor *file;
    const char *fileName;
    int readBytes, writtenBytes;
    unsigned char unknown5c[8];
};
class Message {
public:
    unsigned int id;
    int result;
    MessageDetail details;
    void *locale;
    int args[8];
    void Set(unsigned int value, int status) {
        id = value;
        args[0] = 0; args[1] = 0; args[2] = 0; args[3] = 0;
        args[4] = 0; args[5] = 0; args[6] = 0; args[7] = 0;
        result = status;
    }
    void Send(unsigned int value) {
        id = value;
        result = 0;
        args[0] = 0; args[1] = 0; args[2] = 0; args[3] = 0;
        args[4] = 0; args[5] = 0; args[6] = 0; args[7] = 0;
    }
    void Prompt(int message) {
        Send(24);
        details.message = message;
    }
};
class GCMessage : public Message {
public:
    virtual void Clear();
    int LcGetSlotString(int);
    void LC_SetOptions(int, int, char *);
    // Inferred: compose a message box, its text arguments and its options.
    void Ask(int message, int options, int task) {
        Prompt(message);
        args[0] = 0;
        LC_SetOptions(options, task, 0);
    }
    void AskSlot(int message, int slot, int options, int task) {
        Prompt(message);
        args[0] = 1;
        args[1] = LcGetSlotString(slot);
        LC_SetOptions(options, task, "s");
    }
    void AskLabel(int message, int slot, int options, int task, int name) {
        Prompt(message);
        args[0] = 2;
        args[1] = LcGetSlotString(slot);
        args[2] = name;
        LC_SetOptions(options, task, "ss");
    }
    void AskNamed(int message, int slot, int options, int task, int name, int detail) {
        Prompt(message);
        args[0] = 3;
        args[1] = name;
        args[2] = detail;
        args[3] = LcGetSlotString(slot);
        LC_SetOptions(options, task, "sss");
    }
    void AskReplace(int message, int slot, int options, int task, int name, int detail, int time) {
        Prompt(message);
        args[0] = 4;
        args[1] = name;
        args[2] = detail;
        args[3] = time;
        args[4] = LcGetSlotString(slot);
        LC_SetOptions(options, task, "ssss");
    }
    void AskSpace(int message, int slot, int options, int name, int files, int blocks, int task) {
        Prompt(message);
        args[0] = 4;
        args[1] = LcGetSlotString(slot);
        args[2] = name;
        args[3] = files;
        args[4] = blocks;
        LC_SetOptions(options, task, "ssdd");
    }
    void AskTemporarySpace(int message, int slot, int options, int name, int files, int blocks,
            int temporaryName, int temporaryFiles, int temporaryBlocks, int task) {
        Prompt(message);
        args[0] = 7;
        args[1] = LcGetSlotString(slot);
        args[2] = name;
        args[3] = files;
        args[4] = blocks;
        args[5] = temporaryName;
        args[6] = temporaryFiles;
        args[7] = temporaryBlocks;
        LC_SetOptions(options, task, "ssddsdd");
    }
};
class TaskTrcCheckSpace : public TaskTrcFile {
public:
    int parentID, choice;
    GCMessage *found;
    unsigned int freeBlocks, reclaimedBlocks, neededBlocks;
    unsigned int freeFiles, reclaimedFiles, neededFiles;
    unsigned int totalBlocks, totalFiles, temporaryBlocks, temporaryFiles;
    int exists;
    void Start(const CardID &value, const FullFileInfo &file, int parent, bool notify) {
        Reset(notify);
        card = value; info = file; parentID = parent; choice = 0; exists = 0;
        freeBlocks = 0; reclaimedBlocks = 0; neededBlocks = 0;
        freeFiles = 0; reclaimedFiles = 0; neededFiles = 0; found = 0;
        totalBlocks = 0; totalFiles = 0; temporaryBlocks = 0; temporaryFiles = 0;
        manager->StartTask(this);
    }
};
struct MessageTimer {
    int active;
    unsigned int elapsed, duration;
    int seconds;
    bool Ready() {
        if (active) {
            if (duration < elapsed) { active = 0; return true; }
            return false;
        }
        return true;
    }
    void Start() { active = 1; elapsed = 0; duration = seconds * 1000; }
};
enum UserMessage { UserMessage_None = 0 };
enum TaskID { TaskID_None = 0 };
class GCInterface {
public:
    static GCDriver *mpDriver;
    static GCMessage mTaskMsg;
    static UserMessage mUserMsg;
    static int mReadFailed, mWriteFailed;
    static TaskTrcStart mTaskTrcStartGame;
    static TaskTrc mTaskTrcCardExists;
    static TaskTrcCardInfo mTaskTrcGetCardInfo;
    static TaskTrcLoad mTaskTrcLoadFile;
    static TaskTrcSave mTaskTrcSaveFile;
    static TaskTrcDelete mTaskTrcDeleteFile;
    static TaskTrcFile mTaskTrcListFiles;
    static TaskTrcMount mTaskTrcMount;
    static TaskTrcMountOperation mTaskTrcMountOperation;
    static TaskTrcCheckSpace mTaskTrcCheckSpace;
    static MessageTimer mMsgTimer;
    static GCMessage *Find(const CardID &, const char *, bool);
    static int CheckCard(const CardID &);
    static int ConvertUmsgToOption(UserMessage, int, TaskID);
    static int Choice(int options, int parent) {
        return ConvertUmsgToOption(mUserMsg, options, (TaskID)parent);
    }
    static void UpdateTaskTrcStartGame();
    static void UpdateTaskTrcCardExists();
    static void UpdateTaskTrcGetCardInfo();
    static void UpdateTaskTrcLoadFile();
    static void UpdateTaskTrcSaveFile();
    static void UpdateTaskTrcDeleteFile();
    static void UpdateTaskTrcListFiles();
    static void UpdateTaskTrcMountCard();
    static void UpdateTaskTrcMountCardOperation();
    static void UpdateTaskTrcCheckSpace();
};
}
#endif
