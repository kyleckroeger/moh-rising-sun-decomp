// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "RealmcStartup.h"
#include "StaticInitialization.h"
#include "StartupStorage.h"
using namespace Realmc;

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority != 65535)
        return;
    if (start) {
        new (StartupStorage(gDefaultCardID)) CardID;
        new (StartupStorage(GCInterface::mBlockCalculator)) BlockCalculatorImp;
        new (StartupStorage(GCInterface::mMsgTimer)) MessageTimer;
        new (StartupStorage(GCInterface::mTaskManager)) TaskManager;
        new (StartupStorage(GCInterface::mFindResult)) FindResult;
        new (StartupStorage(GCInterface::mTaskTrcStartGame)) TaskTrcStartGame(GCInterface::mTaskManager);
        new (StartupStorage(GCInterface::mTaskTrcCardExists)) TaskTrcCardExists(GCInterface::mTaskManager);
        new (StartupStorage(GCInterface::mTaskTrcGetCardInfo)) TaskTrcGetCardInfo(GCInterface::mTaskManager);
        new (StartupStorage(GCInterface::mTaskTrcSaveFile)) TaskTrcSaveFile(GCInterface::mTaskManager);
        new (StartupStorage(GCInterface::mTaskTrcLoadFile)) TaskTrcLoadFile(GCInterface::mTaskManager);
        new (StartupStorage(GCInterface::mTaskTrcDeleteFile)) TaskTrcDeleteFile(GCInterface::mTaskManager);
        new (StartupStorage(GCInterface::mTaskTrcListFiles)) TaskTrcListFiles(GCInterface::mTaskManager);
        new (StartupStorage(GCInterface::mTaskCardExists)) TaskSingle(GCInterface::mTaskManager, 10);
        new (StartupStorage(GCInterface::mTaskGetCardInfo)) TaskBasic(GCInterface::mTaskManager, 11);
        new (StartupStorage(GCInterface::mTaskMount)) TaskBasic(GCInterface::mTaskManager, 12);
        new (StartupStorage(GCInterface::mTaskUnmount)) TaskBasic(GCInterface::mTaskManager, 13);
        new (StartupStorage(GCInterface::mTaskOpen)) TaskOpen(GCInterface::mTaskManager);
        new (StartupStorage(GCInterface::mTaskClose)) TaskSingle(GCInterface::mTaskManager, 17);
        new (StartupStorage(GCInterface::mTaskRead)) TaskTransfer(GCInterface::mTaskManager, 20);
        new (StartupStorage(GCInterface::mTaskWrite)) TaskTransfer(GCInterface::mTaskManager, 21);
        new (StartupStorage(GCInterface::mTaskSeek)) TaskSeek(GCInterface::mTaskManager);
        new (StartupStorage(GCInterface::mTaskFlush)) TaskSingle(GCInterface::mTaskManager, 22);
        new (StartupStorage(GCInterface::mTaskDelete)) TaskDelete(GCInterface::mTaskManager, 18);
        new (StartupStorage(GCInterface::mTaskSetAttribute)) TaskNameValue(GCInterface::mTaskManager, 23);
        new (StartupStorage(GCInterface::mTaskFind)) TaskNameValue(GCInterface::mTaskManager, 25);
        new (StartupStorage(GCInterface::mTaskTrcMount)) TaskTrcMount(GCInterface::mTaskManager);
        new (StartupStorage(GCInterface::mTaskTrcMountOperation)) TaskTrcMountOperation(GCInterface::mTaskManager);
        new (StartupStorage(GCInterface::mTaskTrcCheckSpace)) TaskTrcCheckSpace(GCInterface::mTaskManager);
        new (StartupStorage(GCInterface::mTaskMsg)) GCMessage;
    } else {
        GCInterface::mTaskMsg.GCMessage::~GCMessage();
        GCInterface::mFindResult.~FindResult();
        GCInterface::mBlockCalculator.BlockCalculatorImp::~BlockCalculatorImp();
    }
}
