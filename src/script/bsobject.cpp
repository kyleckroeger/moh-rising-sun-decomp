// AI-assisted reconstruction from GR8E69 bsobject.cpp. See docs/Script.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "MemStack.h"
#include "ScriptSystem.h"
#include "ScriptEvents.h"

extern int g_bInMultiplayerMode;
void BotEvent(BSObject *, unsigned short, void *);

static unsigned int g_uniqueIDCount = 0;
BSObject *g_pBSObjectListStart = 0;
BSObject *g_pBSObjectListEnd = 0;
static BSUtilObjectInstanceMemoryAllocator g_pBSObjectAllocator;
// Objects created while the level starts come from this stack instead of the allocator.
static MemStack *g_pBSObjectMemStack = 0;
static unsigned int g_numBSObjectsOnMemStack = 0;

int BSObjectGetMemoryRequirements() {
    return g_pBSObjectAllocator.ComputeNeededSize(sizeof(BSObject), 228, 0);
}

int BSInitBSObject() {
    void *memory = BSUtilGetMemory(BSObjectGetMemoryRequirements(), 0);
    g_pBSObjectAllocator.Init(memory, sizeof(BSObject), 228, 0);
    return 0;
}

void BSFreeAllBSObject() {
    while (g_pBSObjectListStart)
        DestroyBSObject(g_pBSObjectListStart);
    g_pBSObjectListStart = 0;
    g_pBSObjectListEnd = 0;
    delete g_pBSObjectMemStack;
    g_pBSObjectMemStack = 0;
    g_numBSObjectsOnMemStack = 0;
}

int CreateBSObject(const char *name, BSObject **object, BSGO_Basic *gameObject,
                   TriggerObject *nativeObject, void **context) {
    *object = GetFreeBSObject();
    if (context)
        *context = *object;
    (*object)->scriptClass = 0;
    BSFileGetClass(name, &(*object)->scriptClass);
    if (!(*object)->scriptClass)
        return 13;
    (*object)->threads = (BSMachineThread_struct *)BSUtilGetObjectInstanceMemory((*object)->scriptClass);
    (*object)->queueIdentity = g_uniqueIDCount++;
    (*object)->nativeObject = nativeObject;
    (*object)->gameObject.Assign(gameObject);
    (*object)->field_28 = 0;
    // The threads' variables follow the threads.
    unsigned int offset = 0;
    int *values = (int *)((*object)->threads + (*object)->scriptClass->levelCount);
    for (unsigned int i = 0; i < (*object)->scriptClass->levelCount; ++i) {
        BSCode_struct *level = &(*object)->scriptClass->levels[i];
        int result = BSCreateThread(*object, level, &(*object)->threads[i], values + offset);
        if (result)
            return result;
        offset += level->contextWordCount;
    }
    AddBSObjectToList(*object);
    return 0;
}

int DestroyBSObject(BSObject *object) {
    BSObjectTriggerEvent(object, 334, 0, 0, true);
    object->queueIdentity = ~0U;
    for (unsigned int i = 0; i < object->scriptClass->levelCount; ++i)
        BSDestroyThread(&object->threads[i]);
    BSUnregisterTimerEvents(object);
    BSUtilFreeObjectInstanceMemory(object->threads);
    RemoveBSObjectFromList(object);
    FreeBSObject(object);
    return 0;
}

int BSObjectTriggerEvent(BSObject *object, unsigned short event, void *context, BSObject *sender, bool immediate) {
    if (g_bInMultiplayerMode && object && object->scriptClass && object->scriptClass->field_48 == 0x0a987c11)
        BotEvent(object, event, context);
    if (!object) return 0;
    int count = object->scriptClass->levelCount;
    BSMachineThread_struct *thread = object->threads;
    int handled = 0;
    if (object->queueIdentity != ~0U && (object->field_28 || !immediate || event == 41)) {
        for (int i = 0; i < count; ++i, ++thread) {
            BSCode_EventHandlerEntry_struct *handler;
            unsigned short state = BSEventFindDeclaredState(event, thread, &handler);
            if (BSEventFindAnyEventHandler(event, object->scriptClass)) {
                handled = 1;
                if (immediate) BSEventQueueImmediateEvent(object, thread, handler, state, context, sender, event);
                else BSEventTriggerEvent(object, thread, handler, state, context, sender, event);
            }
        }
        if (immediate) BSEventProcessImmediateEvents();
    }
    if (BSEventIsEventMemoryBlock(context) && !handled) BSEventCheckMemBlockReferenceCount(context);
    if (event == 41 && !handled) object->field_28 = 1;
    return handled;
}

void BSInitBSObjectStartupAllocator(int size) {
    delete g_pBSObjectMemStack;
    g_pBSObjectMemStack = new ("source/ai_script/bsobject.cpp:578") MemStack(size);
    g_numBSObjectsOnMemStack = (unsigned int)size / sizeof(BSObject);
}

BSObject *BSGetObjectByIndex(short index) {
    if (index == -1) return 0;
    if (index < (int)g_numBSObjectsOnMemStack)
        return (BSObject *)g_pBSObjectMemStack->base + index;
    return (BSObject *)g_pBSObjectAllocator.GetObjectByIndex(index - g_numBSObjectsOnMemStack);
}

short BSGetIndexByObject(BSObject *object) {
    int index;
    if (g_pBSObjectAllocator.DoWeOwnThisMemory(object))
        index = g_numBSObjectsOnMemStack + g_pBSObjectAllocator.GetIndexOfObject(object);
    else
        index = object - (BSObject *)g_pBSObjectMemStack->base;
    return index;
}

BSObject *GetFreeBSObject() {
    BSObject *object;
    if (BSUtilGetScriptingSystemState() == SCRIPT_SYSTEM_STARTUP)
        object = (BSObject *)g_pBSObjectMemStack->Alloc(sizeof(BSObject), 4);
    else
        object = (BSObject *)g_pBSObjectAllocator.GetFreeElement(true);
    if (object) new (object) BSObject;
    return object;
}

void FreeBSObject(BSObject *object) {
    object->~BSObject();
    if (g_pBSObjectAllocator.DoWeOwnThisMemory(object))
        g_pBSObjectAllocator.FreeElement(object);
}

void AddBSObjectToList(BSObject *object) {
    if (!g_pBSObjectListStart) g_pBSObjectListStart = object;
    else g_pBSObjectListEnd->next = object;
    g_pBSObjectListEnd = object;
    object->next = 0;
}

void RemoveBSObjectFromList(BSObject *object) {
    BSObject *last = 0;
    BSObject **link = &g_pBSObjectListStart;
    BSObject *current = g_pBSObjectListStart;
    while (current) {
        if (current == object) *link = current->next;
        else last = current;
        link = &current->next;
        current = current->next;
    }
    g_pBSObjectListEnd = last;
}
