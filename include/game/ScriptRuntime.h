#ifndef GAME_SCRIPT_RUNTIME_H
#define GAME_SCRIPT_RUNTIME_H

#include "ScriptMachine.h"
#include "BSGameObject.h"
#include "../game-containers/TargetTypes.h"

// Scoped GR8E69 runtime views. Names for fields and View types are descriptive.
// Only the documented accesses/strides are established; these are not complete
// native object types or on-disc formats unless explicitly documented below.
// Use only the established extents.

struct FlexPropList {
    int count;
    int values[0]; // Variable tail, not a complete allocation.
};

// TriggerObject's scoped view lives in TriggerObject.h.
#include "TriggerObject.h"

// Twelve-byte runtime message entry; match fields retain descriptive names.
struct BSCode_MessageHandlerEntry_struct {
    unsigned int code;
    unsigned int matchValue;
    unsigned short messageId;
    unsigned char matchKind;
    unsigned char flags;
};

struct BSMessageRegistration_struct {
    short objectIndex;
    short nextIndex;
    short previousIndex;
    unsigned short stateId;
    BSCode_MessageHandlerEntry_struct *message;
    unsigned char threadIndex;
    unsigned char flags; // +0x0d
    unsigned char unknown0e[2];
};

struct BSCode_EventHandlerEntry_struct {
    unsigned int code;
    unsigned short eventNumber;
    unsigned char queueBucket; // +6: deferred event bucket index.
    unsigned char flags;
};

typedef BSCode_EventHandlerEntry_struct BSEventView;

struct BSCode_StateTableEntry_struct {
    unsigned int code;
    BSEventView *events;
    BSCode_MessageHandlerEntry_struct *messages;
    unsigned short parent;
    unsigned char depth;
    unsigned char messageCount;
    unsigned char eventCount;
};

typedef BSCode_StateTableEntry_struct BSStateView;

// The 28-byte stride is independently used by BSFindAnyEventHandler.
struct BSCode_struct {
    int **codeBases;
    unsigned int field04; // Byte-swapped by BSFileReadClass.
    BSStateView **states;
    unsigned short stateCount;
    unsigned char unknown0e[6];
    unsigned short contextWordCount; // +0x14: instance context words for this level.
    unsigned short initialState; // +0x16
    unsigned char inheritedCodeCount; // +0x18: parent entries preceding this level's own code.
    unsigned char unknown19[3];
};

typedef BSCode_struct BSLevelView;

struct BSClass_struct {
    BSLevelView *levels;
    BSClass_struct *next; // +4: loaded-class list link.
    char name[0]; // +8: inline class-name string prefix; extent is unresolved.
    unsigned char unknown08[64];
    unsigned int field_48; // Compared by the multiplayer event-dispatch hook.
    char *informationFile; // +0x4c: backing .sin buffer.
    char *codeFile; // +0x50: backing .cbs buffer.
    int instanceMemorySize; // +0x54: used by trigger sizing and the instance allocator.
    unsigned short levelCount; // +0x58
    unsigned char loaded; // +0x5a: nonzero skips another class-data read.
    signed char debugMarker; // +0x5b: -1 omits the debug-version diagnostic.
    int stringCount; // +0x5c
    union {
        char **strings;
        int *sharedValues; // +0x60: script instructions read the relocated strings as words.
    };
    unsigned int eventMask[16]; // +0x64: 512 event bits rebuilt by BSFileReadClass.
};

struct BSMachineThread_struct;

// The constructor, pool payload and index stride establish this 48-byte object.
struct BSObject {
    BSClass_struct *scriptClass;
    BSMachineThread_struct *threads;
    TriggerObject *nativeObject;
    WeakPtr<BSGO_Basic, 8> gameObject; // +0x0c; subject at +0x20, non-owning.
    unsigned int queueIdentity; // +0x24
    int field_28; // Event-dispatch gate; complete meaning remains unresolved.
    BSObject *next; // +0x2c: active script-object list.
    BSObject() : scriptClass(0), threads(0), nativeObject(0) {
        gameObject.Assign(0);
        queueIdentity = ~0U;
        field_28 = 0;
        next = 0;
    }
};

typedef char BSGameWeakStorageCheck[sizeof(WeakPtr<BSGO_Basic, 8>) == 24 ? 1 : -1];
typedef char BSObjectStorageCheck[sizeof(BSObject) == 0x30 ? 1 : -1];
void GetScriptPosition(BSObject *, ISceneNode *, CVector3 &);

struct BSMessageListView {
    BSMessageRegistration_struct *handler;
    BSMessageRegistration_struct *registration;
    BSMessageListView *next;
    unsigned short depth;
    unsigned short stateId;
};

struct BSMachineThread_struct {
    int *frame;
    int *stackTop;
    void *context;
    int *instruction;
    BSStateView *state; // +0x10
    BSLevelView *level;
    BSMessageListView *messages;
    unsigned short stateId;
    unsigned short flags;
};

extern BSObject *g_pBSObject;
extern BSMachineThread_struct *g_pbmtThread;
extern BSStateView **g_ppsteStateEntries;
extern BSMessageListView *g_MessageListHead;

extern BSMessageListView *BSMachineGetFreeMessageList();
extern BSMessageRegistration_struct *BSRegisterMessage(
    BSCode_MessageHandlerEntry_struct *, BSObject *, unsigned short,
    BSMachineThread_struct *, BSMessageRegistration_struct **);
extern void BSMessageRemoveHandler(BSMessageRegistration_struct *);

extern BSMessageRegistration_struct **g_MessageRegistrationArray;
extern BSMessageRegistration_struct *g_MessageRegistrationFreeList;
extern BSMessageRegistration_struct *g_MessageRegistrationFreeListHead;
extern int g_iBSMessageRegistrationListSize;
extern BSMessageListView *g_MessageList;
extern unsigned char *g_pBSMachineMemory;
extern int g_pBSMachineMemoryOffset;

extern BSMessageRegistration_struct *BSMessageGetFreeRegistration();
extern BSMessageRegistration_struct *BSGetMessageHandlerByIndex(short);
extern short BSGetMessageHandlerIndex(BSMessageRegistration_struct *);
extern unsigned char BSGetThreadIndex(BSMachineThread_struct *, BSObject *);
extern BSMachineThread_struct *BSGetThreadByIndex(unsigned char, BSObject *);
extern BSObject *BSGetObjectByIndex(short);
extern short BSGetIndexByObject(BSObject *);

struct BSMessageQueueEntryView {
    BSObject *sender;
    BSObject *target;
    BSObject *receiver;
    BSMachineThread_struct *thread;
    TriggerObject *nativeObject;
    void *context;
    unsigned int receiverIdentity;
    BSCode_MessageHandlerEntry_struct *message;
    unsigned short stateId;
    unsigned char unknown22[2];
};
extern int g_MessageQueueHead;
extern int g_MessageQueueTail;
extern BSMessageQueueEntryView g_MessageQueue[];
extern int BSExecuteThread(BSObject *, BSMachineThread_struct *);
extern BSMessageListView *FindCurrentMessageListEntry(BSMachineThread_struct *, BSCode_MessageHandlerEntry_struct *);
extern void BSMessageExecuteHandler(BSMessageRegistration_struct *, BSObject *, BSObject *, TriggerObject *, void *);
#endif
