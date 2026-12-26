// AI-assisted original interfaces; see docs/Script.md. The behaviour-script modules' shared functions, grouped by
// the original file that defines them. The header's name is a project choice.
#ifndef GAME_SCRIPT_SYSTEM_H
#define GAME_SCRIPT_SYSTEM_H
#include "ScriptRuntime.h"
#include "ScriptPool.h"

// Enum tag is recovered; these two value names describe observed startup phases.
enum EScriptSystemState { SCRIPT_SYSTEM_STARTUP = 1, SCRIPT_SYSTEM_RUNNING = 2 };

// bsutil.cpp
void BSUtilInitScriptingSystem(bool);
void BSUtilShutdownScriptingSystem();
void BSUtilUpdate(float);
void *BSUtilGetMemory(int, int);
void *BSUtilGetObjectInstanceMemory(BSClass_struct *);
void BSUtilFreeObjectInstanceMemory(void *);
int BSUtilComputeClassMemoryRequirements(BSClass_struct *);
void LoadPropertyAndPBSPData(bool);
void BSUtilSetScriptingSystemState(EScriptSystemState);
EScriptSystemState BSUtilGetScriptingSystemState();
void BSUtilInitStartupAllocator(int);

// bsobject.cpp
extern BSObject *g_pBSObjectListStart, *g_pBSObjectListEnd;
int BSObjectGetMemoryRequirements();
int BSInitBSObject();
void BSFreeAllBSObject();
int CreateBSObject(const char *, BSObject **, BSGO_Basic *, TriggerObject *, void **);
int DestroyBSObject(BSObject *);
int BSObjectTriggerEvent(BSObject *, unsigned short, void *, BSObject *, bool);
void BSInitBSObjectStartupAllocator(int);
BSObject *GetFreeBSObject();
void FreeBSObject(BSObject *);
void AddBSObjectToList(BSObject *);
void RemoveBSObjectFromList(BSObject *);

// bsmachin.cpp
int BSMachineGetMemoryRequirements();
int BSInitMachine();
int BSEndMachine();
int BSCreateThread(BSObject *, BSCode_struct *, BSMachineThread_struct *, void *);
int BSDestroyThread(BSMachineThread_struct *);
int BSInitMessageFreeList();

// bsmessage.cpp
extern int g_iBSMessageRegistrationListSize;
int BSMessageGetMemoryRequirements();
int BSInitMessage();
int BSEndMessage();
int BSProcessMessages(int);
void BSMessageProcessSingleMessageInQueue();
int BSMessageQueueMessage(BSObject *, BSObject *, TriggerObject *, BSMessageRegistration_struct *, void *);
int BSMessageAreInSameGroup(BSObject *, BSObject *);
int BSMessageIsGroupMember(TriggerObject *, unsigned int);
int BSMessageIsGroupCategoryMember(TriggerObject *, TriggerObject *, unsigned int);
void BSRegisterMessageToEvent(unsigned short, unsigned short, BSObject *);
void BSUnregisterMessageToEvent(unsigned short, unsigned short, BSObject *);
int BSSendMessage(unsigned short, BSObject *, TriggerObject *, BSObject *, void *);

// bsfile.cpp
extern BSClass_struct *g_pcClassList;
int BSFileGetMemoryRequirements();
int BSInitFile();
int BSEndFile();
int BSFileGetClass(const char *, BSClass_struct **);
int BSFileLoadClass(const char *, bool, BSClass_struct **);
int BSFileReadClass(const char *, bool, bool, BSClass_struct **);
void BSFileDeleteClass(BSClass_struct *);
BSClass_struct *GetClassFromDatabase(const char *);
int AddClassToDatabase(BSClass_struct *);
int BSFindAnyEventHandler(unsigned short, BSClass_struct *);

// bsevents.cpp
int BSEventGetMemoryRequirements();
int BSInitEvent();
int BSEndEvent();
int BSEventProcessEvents(int);
int BSEventProcessImmediateEvents();
void BSEventCurrentlyProcessingMessages(bool);
void *BSEventGetEventMemoryBlock(unsigned int);

// bstimer.cpp
int BSTimerGetMemoryRequirements();
void BSInitTimer();
void BSEndTimer();
void BSUpdateTimer(float);
void BSUnregisterTimerEvents(BSObject *);

// bsschedule.cpp
int BSScheduleGetMemoryRequirements();
void BSInitSchedule();
void BSEndSchedule();

// bsbifunc.cpp
int BSInitBIFuncs();
int BSResetBIFuncs();
int BSCleanUpBIFuncs();
int BSUpdateBIFuncs();

// objcreate.cpp
int CreateObjectGetMemoryRequirements();
void InitObjectCreators();
void ShutdownObjectCreators();
void UpdateObjectCreation();
#endif
