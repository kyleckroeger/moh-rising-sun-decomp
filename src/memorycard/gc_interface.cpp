// AI-assisted reconstruction from GR8E69 gc_interface.cpp of the memory-card library: creating the interface, its thread, and the messages it passes; see docs/Memory.md.
#include "RealmcGCInterface.h"
namespace Realmc {
// The initializers with 0 keep these in .sdata, as in the original.
const char *ROOT_DIRECTORY_NAME = 0;
const char *FILENAME_ALL_FILES = "*";
CardID gDefaultCardID;

int GCInterface::mReadFailed = 0;
int GCInterface::mWriteFailed = 0;
int GCInterface::mNoCheckingCardWarning = 0;
GCDriver *GCInterface::mpDriver = 0;
UserMessage GCInterface::mUserMsg = UserMessage_None;
Locale *GCInterface::mpLocale = 0;
void *GCInterface::mStackBuffer = 0;
int GCInterface::mStackSize = 0;
int GCInterface::mExitThread = 0;
GCMessage *GCInterface::mpNewTaskMsg = 0;
unsigned char GCInterface::mMCardThread[792];
unsigned char GCInterface::mMutex[28];
char GCInterface::mCardName[192];
BlockCalculatorImp GCInterface::mBlockCalculator;
MessageTimer GCInterface::mMsgTimer;
TaskManager GCInterface::mTaskManager;
FindResult GCInterface::mFindResult;
TaskTrcStartGame GCInterface::mTaskTrcStartGame(GCInterface::mTaskManager);
TaskTrcCardExists GCInterface::mTaskTrcCardExists(GCInterface::mTaskManager);
TaskTrcGetCardInfo GCInterface::mTaskTrcGetCardInfo(GCInterface::mTaskManager);
TaskTrcSaveFile GCInterface::mTaskTrcSaveFile(GCInterface::mTaskManager);
TaskTrcLoadFile GCInterface::mTaskTrcLoadFile(GCInterface::mTaskManager);
TaskTrcDeleteFile GCInterface::mTaskTrcDeleteFile(GCInterface::mTaskManager);
TaskTrcListFiles GCInterface::mTaskTrcListFiles(GCInterface::mTaskManager);
TaskCardExists GCInterface::mTaskCardExists(GCInterface::mTaskManager);
TaskBasic GCInterface::mTaskGetCardInfo(GCInterface::mTaskManager, TaskID_GetCardInfo);
TaskBasic GCInterface::mTaskMount(GCInterface::mTaskManager, TaskID_Mount);
TaskBasic GCInterface::mTaskUnmount(GCInterface::mTaskManager, TaskID_Unmount);
TaskOpen GCInterface::mTaskOpen(GCInterface::mTaskManager);
TaskFile GCInterface::mTaskClose(GCInterface::mTaskManager, TaskID_Close);
TaskTransfer GCInterface::mTaskRead(GCInterface::mTaskManager, TaskID_Read);
TaskTransfer GCInterface::mTaskWrite(GCInterface::mTaskManager, TaskID_Write);
TaskSeek GCInterface::mTaskSeek(GCInterface::mTaskManager);
TaskFile GCInterface::mTaskFlush(GCInterface::mTaskManager, TaskID_Flush);
TaskDelete GCInterface::mTaskDelete(GCInterface::mTaskManager);
TaskNameValue GCInterface::mTaskSetAttribute(GCInterface::mTaskManager, TaskID_SetAttribute);
TaskNameValue GCInterface::mTaskFind(GCInterface::mTaskManager, TaskID_Find);
TaskTrcMount GCInterface::mTaskTrcMount(GCInterface::mTaskManager);
TaskTrcMountOperation GCInterface::mTaskTrcMountOperation(GCInterface::mTaskManager);
TaskTrcCheckSpace GCInterface::mTaskTrcCheckSpace(GCInterface::mTaskManager);
GCMessage GCInterface::mTaskMsg;

Interface *Interface::CreateInstance(const ConfigSettings &settings) {
    SetMemVectors(settings.memAlloc, settings.memFree);
    if (settings.sizeAlloc && settings.sizeFree)
        SetSizeMemVectors(settings.sizeAlloc, settings.sizeFree);
    if (!gInterface)
        gInterface = new GCInterface(settings);
    else
        gInterface->AddRef();
    return gInterface;
}

GCInterface::GCInterface(const ConfigSettings &config) : InterfaceImp(config) {
    memset(mCardName, 0, sizeof(mCardName));
    mpDriver = 0; mUserMsg = UserMessage_None;
    memset(mMCardThread, 0, sizeof(mMCardThread));
    memset(mMutex, 0, sizeof(mMutex));
    mMsgTimer.seconds = 3;
    mStackBuffer = 0; mStackSize = 0; mExitThread = 0;
    mReadFailed = 0; mWriteFailed = 0;
    mpLocale = &locale;
    mTaskMsg.Init(&locale);
    memset(&mFindResult, 0, sizeof(mFindResult));
    mFindResult.message.Init(&locale);
    mpDriver = new GCDriver(&settings);
    mStackSize = 4096;
    mStackBuffer = AllocateMem("Memcard Stack", mStackSize, 16, 0, 0);
    MUTEX_create(mMutex);
    THREAD_create(mMCardThread, GCMCThread, mStackBuffer, mStackSize, -2);
    CardID card;
    mBlockCalculator.Init(mpDriver, mpDriver->GetSectorSize(card));
}

GCInterface::~GCInterface() {
    MUTEX_lock(mMutex);
    mExitThread = 1;
    MUTEX_unlock(mMutex);
    THREAD_waitexit(mMCardThread, 0);
    MUTEX_destroy(mMutex);
    FreeMem(mStackBuffer);
    delete mpDriver;
}
void GCInterface::GCMCThread() {
    while (!mExitThread) {
        if (!mpNewTaskMsg && mTaskManager.current) {
            MUTEX_lock(mMutex);
            mTaskMsg.Reset();
            mpNewTaskMsg = 0;
            switch (mTaskManager.current->id) {
            case 1: UpdateTaskTrcStartGame(); break;
            case 2: UpdateTaskTrcCardExists(); break;
            case 3: UpdateTaskTrcGetCardInfo(); break;
            case 5: UpdateTaskTrcSaveFile(); break;
            case 4: UpdateTaskTrcLoadFile(); break;
            case 6: UpdateTaskTrcDeleteFile(); break;
            case 7: UpdateTaskTrcListFiles(); break;
            case 8: UpdateTaskTrcMountCard(); break;
            case 9: UpdateTaskTrcMountCardOperation(); break;
            case 29: UpdateTaskTrcCheckSpace(); break;
            case 10: UpdateTaskCardExists(); break;
            case 11: UpdateTaskGetCardInfo(); break;
            case 12: UpdateTaskMount(); break;
            case 13: UpdateTaskUnmount(); break;
            case 16: UpdateTaskOpen(); break;
            case 17: UpdateTaskClose(); break;
            case 20: UpdateTaskRead(); break;
            case 21: UpdateTaskWrite(); break;
            case 19: UpdateTaskSeek(); break;
            case 22: UpdateTaskFlush(); break;
            case 18: UpdateTaskDelete(); break;
            case 23: UpdateTaskSetAttribute(); break;
            case 25: UpdateTaskFindFile(); break;
            }
            if (mTaskMsg.id)
                mpNewTaskMsg = &mTaskMsg;
            MUTEX_unlock(mMutex);
        }
        THREAD_yield(5);
    }
}

Message *GCInterface::GetMessage(int delta) {
    if (mMsgTimer.active) mMsgTimer.elapsed += delta;
    Message *result = 0;
    static GCMessage sMsg;
    sMsg.Reset();
    if (mpNewTaskMsg) {
        MUTEX_lock(mMutex);
        sMsg = *mpNewTaskMsg;
        mpNewTaskMsg = 0;
        result = &sMsg;
        MUTEX_unlock(mMutex);
    }
    return result;
}

void GCInterface::SetTrcMessageFile(const void *file) {
    MUTEX_lock(mMutex);
    locale.SetTrcFile(file);
    MUTEX_unlock(mMutex);
}
void GCInterface::SendMessage(UserMessage message, int value) {
    MUTEX_lock(mMutex);
    mUserMsg = message;
    switch (message) {
    case 8:
        mNoCheckingCardWarning = !value;
        break;
    case 9:
        mMsgTimer.active = 0;
        break;
    }
    MUTEX_unlock(mMutex);
}
int GCInterface::ConvertUmsgToOption(UserMessage message, int options, TaskID task) {
    int found[4];
    char text[128];
    if (task != 1)
        options &= ~0x10;
    int count = 0;
    int bit = 1;
    while (options) {
        if (options & 1)
            found[count++] = bit;
        bit <<= 1;
        options >>= 1;
    }
    if (message == 10 && count > 0)
        return found[0];
    if (message == 11 && count > 1)
        return found[1];
    if (message == 12 && count > 2)
        return found[2];
    if (message == 13 && count > 3)
        return found[3];
    sprintf(text, "Error in GCInterface::ConvertUmsgToOption: received invalid user message, %d\n", message);
    return 0;
}
int GCInterface::CheckCard(const CardID &) {
    if (!mpDriver->IsCardPresent())
        return 3;
    return 0;
}
void GCInterface::ClearTask() {
    mTaskManager.current = 0;
    mTaskMsg.Reset();
}
} // namespace Realmc
