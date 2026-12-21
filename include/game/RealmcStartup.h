// Scoped startup layout for gc_interface.cpp. See docs/Startup.md and docs/Memory.md.
#ifndef GAME_REALMC_STARTUP_H
#define GAME_REALMC_STARTUP_H
#pragma interface
extern "C" void *memset(void *, int, unsigned int);
namespace Realmc {
struct CardID {
    unsigned short slot, type;
    CardID() : slot(0), type(0) {}
};
extern CardID gDefaultCardID;

struct FileInfo;
struct BlockCalculator {
    virtual void Clear() = 0;
    virtual int GetResult() = 0;
    virtual void SetFileInfo(const CardID &, const FileInfo &) = 0;
    virtual ~BlockCalculator() {}
};
struct BlockCalculatorImp : BlockCalculator {
    unsigned char storage[20];
    BlockCalculatorImp();
    virtual void Clear();
    virtual int GetResult();
    virtual void SetFileInfo(const CardID &, const FileInfo &);
};

struct MessageTimer {
    int active, elapsed, unknown08, limit;
    MessageTimer() : active(0), elapsed(0), unknown08(0), limit(0) {}
};
struct Message {
    int id, result;
    unsigned char unknown08[44];
    CardID card;
    unsigned char unknown38[88];
    Message() { id = 0; result = 0; }
};
struct GCMessage : Message {
    GCMessage() { Clear(); }
    virtual ~GCMessage() {}
    void Clear();
};
struct FindResult {
    GCMessage message;
    unsigned char unknown94[36];
};

struct Task;
struct TaskStack {
    Task *tasks[16];
    int count;
    TaskStack() : count(0) {}
};
struct TaskManager {
    Task *current;
    TaskStack stack;
    int publicTasks;
    TaskManager() { current = 0; publicTasks = 0; }
    virtual void StartTask(Task *);
    virtual void EndTask(Task *);
    virtual void UpdateCurrentTask();
};
struct Task {
    TaskManager *manager;
    int id, state, step;
    virtual void Init(bool);
    Task(TaskManager &owner, int type) { id = type; manager = &owner; state = 0; step = 0; }
};
struct GcTask : Task {
    CardID card;
    int result, enable;
    virtual void Init(bool);
    GcTask(TaskManager &owner, int type) : Task(owner, type) { Init(false); }
};
struct TaskTrc : GcTask {
    int unknown20, mounted, opened;
    virtual void Init(bool);
    virtual void Clear();
    TaskTrc(TaskManager &owner, int type) : GcTask(owner, type) { Clear(); }
};
struct FileInfo {
    const char *name;
    int words[11];
    FileInfo() : name(0) {
        words[0] = 0; words[1] = 0; words[2] = 0;
        words[3] = 0; words[4] = 0; words[5] = 0;
        words[6] = 0; words[7] = 0; words[8] = 0;
        words[9] = 0; words[10] = 0;
    }
};
struct StartGameInfo : FileInfo {
    int requiredBlocks;
    CardID card;
    int scanBoth;
    const char *temporaryName;
    int requiredFiles, temporaryBlocks, useTemporary;
    StartGameInfo() {
        requiredBlocks = 0;
        temporaryName = 0;
        requiredFiles = 0;
        temporaryBlocks = 0;
        useTemporary = 0;
        scanBoth = 0;
    }
};
struct FindInfoStruct {
    CardID card;
    unsigned char unknown04[28];
    void Clear();
    FindInfoStruct() { Clear(); }
};
struct TaskTrcStartGame : TaskTrc {
    StartGameInfo info;
    int result;
    virtual void Clear();
    TaskTrcStartGame(TaskManager &owner) : TaskTrc(owner, 1) { Clear(); }
};
struct TaskTrcCardExists : TaskTrc {
    TaskTrcCardExists(TaskManager &owner) : TaskTrc(owner, 2) {
        unknown20 = 0; mounted = 0; opened = 0;
    }
};
struct TaskTrcGetCardInfo : TaskTrc {
    CardID infoCard;
    int freeBytes, freeFiles;
    virtual void Clear();
    TaskTrcGetCardInfo(TaskManager &owner) : TaskTrc(owner, 3) { Clear(); }
};
struct TaskTrcSaveFile : TaskTrc {
    FileInfo info;
    unsigned char unknown5c[36];
    virtual void Clear();
    TaskTrcSaveFile(TaskManager &owner) : TaskTrc(owner, 5) { Clear(); }
};
struct TaskTrcLoadFile : TaskTrc {
    FileInfo info;
    unsigned char unknown5c[8];
    virtual void Clear();
    TaskTrcLoadFile(TaskManager &owner) : TaskTrc(owner, 4) { Clear(); }
};
struct TaskTrcDeleteFile : TaskTrc {
    FileInfo info;
    unsigned char unknown5c[12];
    virtual void Clear();
    TaskTrcDeleteFile(TaskManager &owner) : TaskTrc(owner, 6) { Clear(); }
};
struct TaskTrcListFiles : TaskTrc {
    FileInfo info;
    FindInfoStruct find;
    virtual void Clear();
    TaskTrcListFiles(TaskManager &owner) : TaskTrc(owner, 7) { Clear(); }
};
struct TaskTrcMount : TaskTrc {
    unsigned char unknown2c[20];
    TaskTrcMount(TaskManager &owner) : TaskTrc(owner, 8) {}
};
struct TaskTrcMountOperation : TaskTrc {
    unsigned char unknown2c[28];
    TaskTrcMountOperation(TaskManager &owner) : TaskTrc(owner, 9) {}
};
struct TaskTrcCheckSpace : TaskTrc {
    FileInfo info;
    unsigned char unknown5c[56];
    TaskTrcCheckSpace(TaskManager &owner) : TaskTrc(owner, 29) {}
};

struct TaskBasic : GcTask {
    TaskBasic(TaskManager &owner, int id) : GcTask(owner, id) {}
};
struct TaskSingle : GcTask {
    int value;
    TaskSingle(TaskManager &owner, int id) : GcTask(owner, id), value(0) {}
};
struct TaskOpen : GcTask {
    const char *filename;
    int mode;
    TaskOpen(TaskManager &owner) : GcTask(owner, 16), filename(0), mode(1) {}
};
struct TaskTransfer : GcTask {
    void *file, *buffer;
    int length, done;
    TaskTransfer(TaskManager &owner, int id) : GcTask(owner, id), file(0), buffer(0), length(0), done(0) {}
};
struct TaskSeek : GcTask {
    void *file;
    int position, origin;
    TaskSeek(TaskManager &owner) : GcTask(owner, 19), file(0), position(0), origin(0) {}
};
struct TaskDelete : GcTask {
    char name[36];
    TaskDelete(TaskManager &owner, int id) : GcTask(owner, id) { memset(name, 0, sizeof(name)); }
};
struct TaskNameValue : GcTask {
    char name[36];
    int value;
    TaskNameValue(TaskManager &owner, int id) : GcTask(owner, id) { memset(name, 0, sizeof(name)); value = 0; }
};

struct GCInterface {
    static BlockCalculatorImp mBlockCalculator;
    static MessageTimer mMsgTimer;
    static TaskManager mTaskManager;
    static FindResult mFindResult;
    static TaskTrcStartGame mTaskTrcStartGame;
    static TaskTrcCardExists mTaskTrcCardExists;
    static TaskTrcGetCardInfo mTaskTrcGetCardInfo;
    static TaskTrcSaveFile mTaskTrcSaveFile;
    static TaskTrcLoadFile mTaskTrcLoadFile;
    static TaskTrcDeleteFile mTaskTrcDeleteFile;
    static TaskTrcListFiles mTaskTrcListFiles;
    static TaskSingle mTaskCardExists;
    static TaskBasic mTaskGetCardInfo, mTaskMount, mTaskUnmount;
    static TaskOpen mTaskOpen;
    static TaskSingle mTaskClose;
    static TaskTransfer mTaskRead, mTaskWrite;
    static TaskSeek mTaskSeek;
    static TaskSingle mTaskFlush;
    static TaskDelete mTaskDelete;
    static TaskNameValue mTaskSetAttribute, mTaskFind;
    static TaskTrcMount mTaskTrcMount;
    static TaskTrcMountOperation mTaskTrcMountOperation;
    static TaskTrcCheckSpace mTaskTrcCheckSpace;
    static GCMessage mTaskMsg;
};
} // namespace Realmc
#endif
