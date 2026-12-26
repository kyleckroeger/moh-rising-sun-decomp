// AI-assisted reconstruction of the memory-card library Realmc: its messages, its tasks and the GameCube interface that runs
// them; see docs/Memory.md and docs/research/card-trc.md. The library's other files do not read this one: their string
// pools lack the labels of the message helpers.
// Class, method and static member names come from the symbol table. Member names and enumerators are inferred.
// So are the names of the task classes without a table (TaskBasic, TaskTransfer and so on).
#ifndef GAME_REALMC_GC_INTERFACE_H
#define GAME_REALMC_GC_INTERFACE_H
#include "RealmcGCDriver.h"
namespace Realmc {
class GCMessage : public Message {
  public:
    GCMessage() { Clear(); }
    virtual ~GCMessage() {}
    // Clears the message and gives it the strings to use. The name is inferred.
    void Init(Locale *strings) {
        Clear();
        locale = strings;
    }
    void Clear() {
        id = 0;
        result = 0;
        args[0] = 0; args[1] = 0; args[2] = 0; args[3] = 0;
        args[4] = 0; args[5] = 0; args[6] = 0; args[7] = 0;
    }
    // Both are defined inline in trctasks.cpp: in no other file are the slots' names present.
    unsigned short *LcGetSlotString(int slot);
    void LC_SetOptions(int options, int task, char *signature);
    // The helpers below are inlined everywhere; their names are inferred.
    void Reset() {
        id = 0;
        result = 0;
        args[0] = 0; args[1] = 0; args[2] = 0; args[3] = 0;
        args[4] = 0; args[5] = 0; args[6] = 0; args[7] = 0;
    }
    void Set(unsigned int message, int status) {
        id = message;
        args[0] = 0; args[1] = 0; args[2] = 0; args[3] = 0;
        args[4] = 0; args[5] = 0; args[6] = 0; args[7] = 0;
        result = status;
    }
    void Send(unsigned int message) {
        id = message;
        result = 0;
        args[0] = 0; args[1] = 0; args[2] = 0; args[3] = 0;
        args[4] = 0; args[5] = 0; args[6] = 0; args[7] = 0;
    }
    void Prompt(int message) {
        Send(24);
        details.textID = message;
    }
    // Compose a message box, its text arguments and its options.
    void Ask(int message, int options, int task) {
        Prompt(message);
        args[0] = 0;
        LC_SetOptions(options, task, 0);
    }
    void AskSlot(int message, int slot, int options, int task) {
        Prompt(message);
        args[0] = 1;
        args[1] = (int)LcGetSlotString(slot);
        LC_SetOptions(options, task, "s");
    }
    void AskLabel(int message, int slot, int options, int task, const unsigned short *name) {
        Prompt(message);
        args[0] = 2;
        args[1] = (int)LcGetSlotString(slot);
        args[2] = (int)name;
        LC_SetOptions(options, task, "ss");
    }
    void AskNamed(int message, int slot, int options, int task, const unsigned short *name,
            const unsigned short *detail) {
        Prompt(message);
        args[0] = 3;
        args[1] = (int)name;
        args[2] = (int)detail;
        args[3] = (int)LcGetSlotString(slot);
        LC_SetOptions(options, task, "sss");
    }
    void AskReplace(int message, int slot, int options, int task, const unsigned short *name,
            const unsigned short *detail, const unsigned short *time) {
        Prompt(message);
        args[0] = 4;
        args[1] = (int)name;
        args[2] = (int)detail;
        args[3] = (int)time;
        args[4] = (int)LcGetSlotString(slot);
        LC_SetOptions(options, task, "ssss");
    }
    void AskSpace(int message, int slot, int options, const unsigned short *name, int files, int blocks, int task) {
        Prompt(message);
        args[0] = 4;
        args[1] = (int)LcGetSlotString(slot);
        args[2] = (int)name;
        args[3] = files;
        args[4] = blocks;
        LC_SetOptions(options, task, "ssdd");
    }
    void AskTemporarySpace(int message, int slot, int options, const unsigned short *name, int files, int blocks,
            const unsigned short *temporaryName, int temporaryFiles, int temporaryBlocks, int task) {
        Prompt(message);
        args[0] = 7;
        args[1] = (int)LcGetSlotString(slot);
        args[2] = (int)name;
        args[3] = files;
        args[4] = blocks;
        args[5] = (int)temporaryName;
        args[6] = temporaryFiles;
        args[7] = temporaryBlocks;
        LC_SetOptions(options, task, "ssddsdd");
    }
};
// What a search found; the name points into its own copy.
struct FindResult {
    GCMessage message;
    char fileName[36]; // +0x94
};

enum TaskID {
    TaskID_None = 0,
    TaskID_TrcStartGame = 1,
    TaskID_TrcCardExists = 2,
    TaskID_TrcGetCardInfo = 3,
    TaskID_TrcLoadFile = 4,
    TaskID_TrcSaveFile = 5,
    TaskID_TrcDeleteFile = 6,
    TaskID_TrcListFiles = 7,
    TaskID_TrcMount = 8,
    TaskID_TrcMountOperation = 9,
    TaskID_CardExists = 10,
    TaskID_GetCardInfo = 11,
    TaskID_Mount = 12,
    TaskID_Unmount = 13,
    TaskID_Open = 16,
    TaskID_Close = 17,
    TaskID_Delete = 18,
    TaskID_Seek = 19,
    TaskID_Read = 20,
    TaskID_Write = 21,
    TaskID_Flush = 22,
    TaskID_SetAttribute = 23,
    TaskID_Find = 25,
    TaskID_TrcCheckSpace = 29
};

class Task;
// The tasks waiting under the current one; the name is inferred.
struct TaskStack {
    Task *tasks[16];
    int count; // +0x40
    TaskStack() : count(0) {}
    void Push(Task *task) {
        if (count <= 15)
            tasks[count++] = task;
    }
    void Pop(Task *&task) {
        if (count > 0)
            task = tasks[--count];
        else
            task = 0;
    }
};
class TaskManager {
  public:
    Task *current;
    TaskStack stack; // +0x04
    int publicTasks; // +0x48
    TaskManager() { current = 0; publicTasks = 0; }
    virtual void StartTask(Task *);
    virtual void EndTask(Task *);
    virtual void UpdateCurrentTask() {}
    int IsPublicTrcTask(Task *);
    void TrcSingletonAssert(Task *);
};
class Task {
  public:
    TaskManager *manager;
    int id;    // +0x04; a TaskID.
    int state; // +0x08
    int step;  // +0x0c
    Task(TaskManager &owner, int type) { id = type; manager = &owner; state = 0; step = 0; }
    virtual void Init(bool) = 0;
    void Next(int value) { state = value; step = 0; }
    void End() { manager->EndTask(this); }
};
inline void TaskManager::StartTask(Task *task) {
    TrcSingletonAssert(task);
    if (current)
        stack.Push(current);
    current = task;
    task->state = 0;
    task->step = 0;
    if (IsPublicTrcTask(task))
        publicTasks++;
}
inline void TaskManager::EndTask(Task *task) {
    stack.Pop(current);
    if (IsPublicTrcTask(task)) publicTasks--;
}

class GcTask : public Task {
  public:
    CardID card; // +0x14
    int result;  // +0x18
    int enable;  // +0x1c; whether the task reports a message.
    GcTask(TaskManager &owner, int type) : Task(owner, type) { Init(false); }
    virtual void Init(bool notify) {
        card.slot = 0;
        result = 27;
        enable = notify;
        state = 0;
    }
};
class TaskTrc : public GcTask {
  public:
    OpenFileDescriptor *file; // +0x20; the loading task's.
    int mounted, opened;      // +0x24
    TaskTrc(TaskManager &owner, int type) : GcTask(owner, type) { Clear(); }
    virtual void Init(bool notify) {
        Clear();
        GcTask::Init(notify);
    }
    virtual void Clear() {
        file = 0;
        mounted = 0;
        opened = 0;
    }
    void Start() {
        Clear();
        TaskTrc::Init(true);
    }
};
inline int TaskManager::IsPublicTrcTask(Task *task) {
    if (task) {
        switch (task->id) {
        case TaskID_TrcStartGame:
        case TaskID_TrcCardExists:
        case TaskID_TrcGetCardInfo:
        case TaskID_TrcLoadFile:
        case TaskID_TrcSaveFile:
        case TaskID_TrcDeleteFile:
        case TaskID_TrcListFiles:
            return 1;
        }
    }
    return 0;
}
// The retail assertion has no side effects. The predicate is inferred from IsPublicTrcTask and StartTask; only the null
// test survives optimization.
static inline void TrcAssert(bool) {}
inline void TaskManager::TrcSingletonAssert(Task *task) {
    if (task && task->id >= TaskID_TrcStartGame && task->id <= TaskID_TrcListFiles)
        TrcAssert(task != current);
}

class TaskTrcStartGame : public TaskTrc {
  public:
    StartGameInfo info; // +0x2c
    int finalResult;    // +0x78
    TaskTrcStartGame(TaskManager &owner) : TaskTrc(owner, TaskID_TrcStartGame) { Clear(); }
    virtual void Clear() {
        TaskTrc::Clear();
        memset(&info, 0, sizeof(info));
        finalResult = 0;
    }
};
class TaskTrcCardExists : public TaskTrc {
  public:
    TaskTrcCardExists(TaskManager &owner) : TaskTrc(owner, TaskID_TrcCardExists) { TaskTrc::Clear(); }
};
class TaskTrcGetCardInfo : public TaskTrc {
  public:
    CardInfo cardInfo; // +0x2c
    TaskTrcGetCardInfo(TaskManager &owner) : TaskTrc(owner, TaskID_TrcGetCardInfo) { Clear(); }
    virtual void Clear() {
        TaskTrc::Clear();
        memset(&cardInfo, 0, sizeof(cardInfo));
    }
};
class TaskTrcSaveFile : public TaskTrc {
  public:
    FileInfo info;             // +0x2c
    int unknown5c, unknown60;
    OpenFileDescriptor *handle; // +0x64
    int unknown68;
    const char *originalName;  // +0x6c
    int driverResult;          // +0x70
    int choice, fileCount;     // +0x74
    int unknown7c;
    TaskTrcSaveFile(TaskManager &owner) : TaskTrc(owner, TaskID_TrcSaveFile) { Clear(); }
    virtual void Clear() {
        TaskTrc::Clear();
        memset(&info, 0, sizeof(info));
        unknown5c = 0;
        unknown60 = 0;
        handle = 0;
        unknown68 = 0;
        originalName = 0;
        driverResult = 15;
        choice = 0;
        fileCount = 0;
        unknown7c = 0;
    }
};
class TaskTrcListFiles : public TaskTrc {
  public:
    FileInfo info;       // +0x2c
    FindInfoStruct find; // +0x5c
    int unknown78;       // Set to 4 by TrcListFiles.
    TaskTrcListFiles(TaskManager &owner) : TaskTrc(owner, TaskID_TrcListFiles) { Clear(); }
    virtual void Clear() {
        TaskTrc::Clear();
        memset(&info, 0, sizeof(info));
        mounted = 0;
    }
};
class TaskTrcLoadFile : public TaskTrc {
  public:
    FileInfo info;               // +0x2c
    int unknown5c, driverResult; // +0x5c
    TaskTrcLoadFile(TaskManager &owner) : TaskTrc(owner, TaskID_TrcLoadFile) { Clear(); }
    virtual void Clear() {
        TaskTrc::Clear();
        memset(&info, 0, sizeof(info));
        file = 0;
        driverResult = 15;
        unknown5c = 0;
    }
};
class TaskTrcDeleteFile : public TaskTrc {
  public:
    FileInfo info;                       // +0x2c
    int unknown5c, driverResult, choice; // +0x5c
    TaskTrcDeleteFile(TaskManager &owner) : TaskTrc(owner, TaskID_TrcDeleteFile) { Clear(); }
    virtual void Clear() {
        TaskTrc::Clear();
        memset(&info, 0, sizeof(info));
        unknown5c = 0;
        driverResult = 15;
        choice = 0;
    }
};
// The three tasks the others start. Start's name is inferred.
class TaskTrcMount : public TaskTrc {
  public:
    int choice, formatResult, parentID, keepMounted, removed; // +0x2c
    TaskTrcMount(TaskManager &owner) : TaskTrc(owner, TaskID_TrcMount) {}
    void Start(const CardID &value, int parent) {
        GcTask::Init(false);
        card = value; choice = 0; keepMounted = 0;
        parentID = parent; formatResult = 15; removed = 0;
        manager->StartTask(this);
    }
};
class TaskTrcMountOperation : public TaskTrc {
  public:
    int choice, parentID, driverResult, foundCard, wrongDevice, success, ioError; // +0x2c
    TaskTrcMountOperation(TaskManager &owner) : TaskTrc(owner, TaskID_TrcMountOperation) {}
    void Start(const CardID &value, int parent) {
        GcTask::Init(false);
        card = value; choice = 0; mounted = 0;
        parentID = parent; driverResult = 16;
        foundCard = 0; wrongDevice = 0; success = 0; ioError = 0;
        manager->StartTask(this);
    }
};
class TaskTrcCheckSpace : public TaskTrc {
  public:
    FileInfo info;        // +0x2c
    int parentID, choice; // +0x5c
    GCMessage *found;     // +0x64
    unsigned int freeBlocks, reclaimedBlocks, neededBlocks;
    unsigned int freeFiles, reclaimedFiles, neededFiles;
    unsigned int totalBlocks, totalFiles, temporaryBlocks, temporaryFiles;
    int exists;
    TaskTrcCheckSpace(TaskManager &owner) : TaskTrc(owner, TaskID_TrcCheckSpace) {}
    void Start(const CardID &value, const FileInfo &wanted, int parent, bool notify) {
        GcTask::Init(notify);
        card = value; info = wanted; parentID = parent; choice = 0; exists = 0;
        freeBlocks = 0; reclaimedBlocks = 0; neededBlocks = 0;
        freeFiles = 0; reclaimedFiles = 0; neededFiles = 0; found = 0;
        totalBlocks = 0; totalFiles = 0; temporaryBlocks = 0; temporaryFiles = 0;
        manager->StartTask(this);
    }
};

class TaskBasic : public GcTask {
  public:
    TaskBasic(TaskManager &owner, int id) : GcTask(owner, id) {}
};
class TaskCardExists : public GcTask {
  public:
    int unknown20;
    TaskCardExists(TaskManager &owner) : GcTask(owner, TaskID_CardExists), unknown20(0) {}
};
class TaskFile : public GcTask {
  public:
    OpenFileDescriptor *file; // +0x20
    TaskFile(TaskManager &owner, int id) : GcTask(owner, id), file(0) {}
};
class TaskOpen : public GcTask {
  public:
    const FileInfo *info; // +0x20
    FileOpenMode mode;    // +0x24
    TaskOpen(TaskManager &owner) : GcTask(owner, TaskID_Open), info(0), mode(FileOpenMode_Read) {}
};
class TaskTransfer : public GcTask {
  public:
    OpenFileDescriptor *file; // +0x20
    void *buffer;             // +0x24
    int length, done;         // +0x28
    TaskTransfer(TaskManager &owner, int id) : GcTask(owner, id), file(0), buffer(0), length(0), done(0) {}
};
class TaskSeek : public GcTask {
  public:
    OpenFileDescriptor *file; // +0x20
    int position;             // +0x24
    SeekFrom origin;          // +0x28
    TaskSeek(TaskManager &owner) : GcTask(owner, TaskID_Seek), file(0), position(0), origin(SeekFrom_Start) {}
};
class TaskDelete : public GcTask {
  public:
    char name[36]; // +0x20
    TaskDelete(TaskManager &owner) : GcTask(owner, TaskID_Delete) { memset(name, 0, sizeof(name)); }
};
class TaskNameValue : public GcTask {
  public:
    char name[36]; // +0x20
    int value;     // +0x44; the files found, or the attribute to set.
    TaskNameValue(TaskManager &owner, int id) : GcTask(owner, id) { memset(name, 0, sizeof(name)); value = 0; }
};

// GetMessage adds its argument to elapsed while active is set; the interface's constructor sets seconds to 3.
struct MessageTimer {
    int active;
    unsigned int elapsed, duration; // +0x04
    int seconds;                    // +0x0c
    MessageTimer() : active(0), elapsed(0), duration(0), seconds(0) {}
    bool Ready() {
        if (active) {
            if (duration < elapsed) { active = 0; return true; }
            return false;
        }
        return true;
    }
    void Start() { active = 1; elapsed = 0; duration = seconds * 1000; }
};

class GCInterface : public InterfaceImp {
  public:
    GCInterface(const ConfigSettings &);
    virtual ~GCInterface();
    virtual void TrcStartGame(const StartGameInfo &);
    virtual void TrcCardExists(const CardID &);
    virtual void TrcGetCardInfo(const CardID &);
    virtual void TrcLoadFile(const CardID &, const FileInfo &);
    virtual void TrcSaveFile(const CardID &, const FileInfo &);
    virtual void TrcDeleteFile(const CardID &, const FileInfo &);
    virtual void TrcListFiles(const CardID &, const FileInfo &);
    virtual void CardExists(const CardID &);
    virtual void GetCardInfo(const CardID &);
    virtual void OpenFile(const CardID &, const FileInfo &, FileOpenMode);
    virtual void CloseFile(OpenFileDescriptor *);
    virtual void DeleteFile(const CardID &, const char *, const char *);
    virtual void Read(OpenFileDescriptor *, void *, int);
    virtual void Write(OpenFileDescriptor *, void *, int);
    virtual void Seek(OpenFileDescriptor *, int, SeekFrom);
    virtual void Flush(OpenFileDescriptor *);
    virtual void SetFileAttribute(const CardID &, const char *, const char *, FileAttribute);
    virtual void FindFile(const CardID &, const char *, const char *);
    virtual Message *GetMessage(int);
    virtual void SendMessage(UserMessage, int);
    virtual void SetTrcMessageFile(const void *);
    virtual int IsBusy() { return mTaskManager.current ? 1 : 0; }
    virtual wchar_t *GetCardName(const CardID &);
    virtual int GetBlockSize(const CardID &card) { return mpDriver->GetSectorSize(card); }
    virtual BlockCalculator *GetBlockCalculator() { return &mBlockCalculator; }
    virtual void Mount(const CardID &);
    virtual void Unmount(const CardID &);
    virtual void ClearTask();
    static wchar_t *GetCardName(const CardID &, wchar_t *, int);
    static int CheckCard(const CardID &);
    static GCMessage *Find(const CardID &, const char *, bool);
    static int ConvertUmsgToOption(UserMessage, int, TaskID);
    static void GCMCThread();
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
    static void UpdateTaskCardExists();
    static void UpdateTaskGetCardInfo();
    static void UpdateTaskMount();
    static void UpdateTaskUnmount();
    static void UpdateTaskOpen();
    static void UpdateTaskClose();
    static void UpdateTaskRead();
    static void UpdateTaskWrite();
    static void UpdateTaskSeek();
    static void UpdateTaskFlush();
    static void UpdateTaskDelete();
    static void UpdateTaskSetAttribute();
    static void UpdateTaskFindFile();

    static int mReadFailed;
    static int mWriteFailed;
    static int mNoCheckingCardWarning;
    static GCDriver *mpDriver;
    static UserMessage mUserMsg;
    static Locale *mpLocale;
    static void *mStackBuffer;
    static int mStackSize;
    static int mExitThread;
    static GCMessage *mpNewTaskMsg;
    static unsigned char mMCardThread[792];
    static unsigned char mMutex[28];
    static char mCardName[192];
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
    static TaskCardExists mTaskCardExists;
    static TaskBasic mTaskGetCardInfo, mTaskMount, mTaskUnmount;
    static TaskOpen mTaskOpen;
    static TaskFile mTaskClose;
    static TaskTransfer mTaskRead, mTaskWrite;
    static TaskSeek mTaskSeek;
    static TaskFile mTaskFlush;
    static TaskDelete mTaskDelete;
    static TaskNameValue mTaskSetAttribute, mTaskFind;
    static TaskTrcMount mTaskTrcMount;
    static TaskTrcMountOperation mTaskTrcMountOperation;
    static TaskTrcCheckSpace mTaskTrcCheckSpace;
    static GCMessage mTaskMsg;
};
} // namespace Realmc
#endif
