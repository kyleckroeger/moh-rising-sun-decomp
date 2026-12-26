// AI-assisted reconstruction from GR8E69 bsevents.cpp. See docs/Script.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "ScriptSystem.h"
#include "ScriptEvents.h"

int Gameloop_QueryState();

BSUtilObjectInstanceMemoryAllocator g_pMemBlockAllocator;
static BSEventModuleView g_BSEventModule;

int BSEventGetMemoryRequirements() {
    return 16 * sizeof(BSEventBucketView) + 256 * sizeof(BSEventRecord_struct)
        + g_pMemBlockAllocator.ComputeNeededSize(sizeof(BSEventMemoryView), 128, 0);
}

int BSInitEvent() {
    DWI_charfill(&g_BSEventModule, sizeof(g_BSEventModule), 0);
    g_BSEventModule.memory = (unsigned char *)BSUtilGetMemory(BSEventGetMemoryRequirements(), 0);
    g_BSEventModule.buckets = (BSEventBucketView *)g_BSEventModule.memory;
    g_BSEventModule.memoryOffset = 16 * sizeof(BSEventBucketView);
    for (int i = 0; i < 16; ++i) {
        g_BSEventModule.buckets[i].head = 0;
        g_BSEventModule.buckets[i].tail = 0;
    }
    g_BSEventModule.records = (BSEventRecord_struct *)(g_BSEventModule.memory + g_BSEventModule.memoryOffset);
    g_BSEventModule.memoryOffset += 256 * sizeof(BSEventRecord_struct);
    g_BSEventModule.freeHead = g_BSEventModule.records;
    // Preserve the original full-size clear from the record-array address.
    DWI_charfill(g_BSEventModule.records, BSEventGetMemoryRequirements(), 0);
    for (int i = 0; i < 255; ++i)
        g_BSEventModule.records[i].next = &g_BSEventModule.records[i + 1];
    g_BSEventModule.records[255].next = 0;
    g_BSEventModule.pendingHead = 0;
    g_BSEventModule.pendingTail = 0;
    g_pMemBlockAllocator.Init(g_BSEventModule.memory + g_BSEventModule.memoryOffset, sizeof(BSEventMemoryView), 128, 0);
    g_BSEventModule.memoryOffset += g_pMemBlockAllocator.ComputeNeededSize(sizeof(BSEventMemoryView), 128, 0);
    g_BSEventModule.immediateHead = 0;
    g_BSEventModule.processingState = 0;
    return 0;
}

int BSEndEvent() {
    g_BSEventModule.buckets = 0;
    g_BSEventModule.records = 0;
    g_BSEventModule.freeHead = 0;
    return 0;
}

void BSEventIncrimentReferenceCount(void *memory) {
    ++((BSEventMemoryView *)memory)->referenceCount;
}

void BSEventDecrimentReferenceCount(void *memory) {
    BSEventMemoryView *block = (BSEventMemoryView *)memory;
    // The original checks the sentinel after decrementing.
    --block->referenceCount;
    if (block->referenceCount <= 0 && block->referenceCount != -65536) {
        block->referenceCount = -65536;
        g_pMemBlockAllocator.FreeElement(block);
    }
}

int BSEventTriggerEvent(BSObject *object, BSMachineThread_struct *thread, BSCode_EventHandlerEntry_struct *handler, unsigned short state, void *context, BSObject *sender, unsigned short event) {
    int owned = 0;
    if (g_pMemBlockAllocator.DoWeOwnThisMemory(context)) owned = 1;
    if (owned) BSEventIncrimentReferenceCount(context);
    if (object->queueIdentity == ~0U) {
        if (owned) BSEventDecrimentReferenceCount(context);
        return 14;
    }
    BSEventRecord_struct *record = BSEventGetFreeEventRecord();
    record->thread = thread;
    record->next = 0;
    record->declaredState = state;
    record->eventNumber = event;
    record->context = context;
    record->sender = sender;
    record->object = object;
    record->handler = handler;
    record->objectIdentity = object->queueIdentity;
    record->ownsEventMemory = owned;
    int bucket = 1;
    if (handler) bucket = handler->queueBucket;
    if (g_BSEventModule.buckets[bucket].tail)
        g_BSEventModule.buckets[bucket].tail->next = record;
    g_BSEventModule.buckets[bucket].tail = record;
    if (!g_BSEventModule.buckets[bucket].head)
        g_BSEventModule.buckets[bucket].head = record;
    return 0;
}

int BSEventQueueImmediateEvent(BSObject *object, BSMachineThread_struct *thread, BSCode_EventHandlerEntry_struct *handler, unsigned short state, void *context, BSObject *sender, unsigned short event) {
    int owned = 0;
    if (g_pMemBlockAllocator.DoWeOwnThisMemory(context)) owned = 1;
    if (owned) BSEventIncrimentReferenceCount(context);
    if (object->queueIdentity == ~0U) {
        if (owned) BSEventDecrimentReferenceCount(context);
        return 14;
    }
    BSEventRecord_struct *record = BSEventGetFreeEventRecord();
    record->thread = thread;
    record->next = 0;
    record->declaredState = state;
    record->handler = handler;
    record->eventNumber = event;
    record->context = context;
    record->sender = sender;
    record->object = object;
    record->objectIdentity = object->queueIdentity;
    record->ownsEventMemory = owned;
    if (g_BSEventModule.immediateHead) {
        g_BSEventModule.immediateTail->next = record;
        g_BSEventModule.immediateTail = record;
    } else {
        g_BSEventModule.immediateHead = record;
        g_BSEventModule.immediateTail = record;
    }
    return 0;
}

int BSEventProcessImmediateEvents() {
    if (!g_BSEventModule.processingState) {
        BSEventRecord_struct *record = g_BSEventModule.immediateHead;
        BSEventRecord_struct *last = 0;
        g_BSEventModule.processingState = 2;
        while (record) {
            BSEventProcessSingleEvent(record);
            if (record->ownsEventMemory) BSEventDecrimentReferenceCount(record->context);
            last = record;
            record = record->next;
        }
        if (g_BSEventModule.immediateHead) {
            last->next = g_BSEventModule.freeHead;
            g_BSEventModule.freeHead = g_BSEventModule.immediateHead;
        }
        g_BSEventModule.immediateHead = 0;
        g_BSEventModule.immediateTail = 0;
        g_BSEventModule.processingState = 0;
    }
    return 0;
}

int BSEventProcessEvents(int limit) {
    g_BSEventModule.processingState = 1;
    int found = 0;
    BSEventRecord_struct *tail = 0;
    for (int i = 0; i < 16; ++i) {
        if (g_BSEventModule.buckets[i].head) {
            if (found) {
                tail->next = g_BSEventModule.buckets[i].head;
                g_BSEventModule.pendingTail = g_BSEventModule.buckets[i].tail;
                tail = g_BSEventModule.buckets[i].tail;
            } else {
                if (g_BSEventModule.pendingTail)
                    g_BSEventModule.pendingTail->next = g_BSEventModule.buckets[i].head;
                else
                    g_BSEventModule.pendingHead = g_BSEventModule.buckets[i].head;
                // The original leaves pendingTail unchanged for this first bucket.
                found = 1;
                tail = g_BSEventModule.buckets[i].tail;
            }
        }
        g_BSEventModule.buckets[i].head = 0;
        g_BSEventModule.buckets[i].tail = 0;
    }
    BSEventRecord_struct *record = g_BSEventModule.pendingHead;
    int count = 0;
    BSEventRecord_struct *last = 0;
    while (record && count < limit) {
        g_BSEventModule.current = record;
        BSEventProcessSingleEvent(record);
        if (record->ownsEventMemory) BSEventDecrimentReferenceCount(record->context);
        last = record;
        ++count;
        record = record->next;
        g_BSEventModule.processingState = 0;
        BSEventProcessImmediateEvents();
        g_BSEventModule.processingState = 1;
    }
    if (last) {
        last->next = g_BSEventModule.freeHead;
        g_BSEventModule.freeHead = g_BSEventModule.pendingHead;
    }
    g_BSEventModule.pendingHead = record;
    if (!record) g_BSEventModule.pendingTail = 0;
    g_BSEventModule.processingState = 0;
    return 0;
}

int BSEventFindAnyEventHandler(unsigned short event, BSClass_struct *scriptClass) {
    int mask = 1 << (event & 31);
    if (scriptClass->eventMask[event >> 5] & mask) return 1;
    return 0;
}

unsigned short BSEventFindDeclaredState(unsigned short event, BSMachineThread_struct *thread, BSCode_EventHandlerEntry_struct **handler) {
    BSStateView **states = thread->level->states;
    unsigned short state = thread->stateId;
    while (state != 0xffff) {
        BSStateView *entry = states[state];
        BSCode_EventHandlerEntry_struct *candidate = entry->events;
        for (int i = 0; i < entry->eventCount; ++i, ++candidate) {
            if (candidate->flags & 4) { *handler = 0; return 0xffff; }
            if (candidate->eventNumber == event) {
                if (candidate->flags & 1) {
                    *handler = candidate;
                    return state;
                }
                *handler = 0;
                return 0xffff;
            }
            if (candidate->eventNumber > event) break;
        }
        state = states[state]->parent;
    }
    *handler = 0;
    return 0xffff;
}

void *BSEventGetEventMemoryBlock(unsigned int) {
    BSEventMemoryView *block = (BSEventMemoryView *)g_pMemBlockAllocator.GetFreeElement(true);
    block->referenceCount = 0;
    return block;
}

void BSEventCheckMemBlockReferenceCount(void *memory) {
    BSEventMemoryView *block = (BSEventMemoryView *)memory;
    if (block->referenceCount <= 0 && block->referenceCount != -65536) {
        block->referenceCount = -65536;
        g_pMemBlockAllocator.FreeElement(block);
    }
}

int BSEventIsEventMemoryBlock(void *memory) {
    return g_pMemBlockAllocator.DoWeOwnThisMemory(memory);
}

void BSEventCurrentlyProcessingMessages(bool processing) {
    if (processing) g_BSEventModule.processingState = 3;
    else g_BSEventModule.processingState = 0;
}

int BSEventProcessSingleEvent(BSEventRecord_struct *record) {
    int result = 0;
    int execute = 0;
    BSCode_EventHandlerEntry_struct *handler = 0;
    BSMachineThread_struct *thread = record->thread;
    if (record->object->queueIdentity != record->objectIdentity) return 0;
    unsigned short state = BSEventFindDeclaredState(record->eventNumber, thread, &handler);
    int gameState = Gameloop_QueryState();
    if (handler && gameState != 4 && gameState != 5) {
        if (state != record->declaredState) execute = (handler->flags >> 1) & 1;
        else execute = 1;
    }
    if (record->eventNumber == 41) record->object->field_28 = 1;
    if (execute) {
        unsigned int code = handler->code;
        thread->stackTop = g_piStackTop + 3;
        thread->frame = g_piStackTop + 2;
        thread->stackTop[-1] = (int)record->context;
        *thread->stackTop = (int)record->sender;
        thread->instruction = thread->level->codeBases[code >> 24] + (code & 0xffffff);
        result = BSExecuteThread(record->object, record->thread);
    }
    return result;
}

BSEventRecord_struct *BSEventGetFreeEventRecord() {
    BSEventRecord_struct *record = g_BSEventModule.freeHead;
    g_BSEventModule.freeHead = record->next;
    return record;
}
