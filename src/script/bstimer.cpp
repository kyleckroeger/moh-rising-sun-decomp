// AI-assisted reconstruction from GR8E69 bstimer.cpp. See docs/Script.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "ScriptSystem.h"
#include "ScriptTimers.h"

static BSTimerBucketView *g_pTimerHashTable;
static BSTimerEvent_struct *g_pTimerEventArray;
static BSTimerEvent_struct *g_pFreeTimerEventHead;
static int g_LastHashIndex;
static float g_CurrentTime;
static unsigned char *g_pBSTimerMemory;
static int g_pBSTimerMemoryOffset;

int BSTimerGetMemoryRequirements() { return 7104; }

void BSInitTimer() {
    g_pBSTimerMemory = (unsigned char *)BSUtilGetMemory(BSTimerGetMemoryRequirements(), 0);
    g_pTimerHashTable = (BSTimerBucketView *)g_pBSTimerMemory;
    g_pBSTimerMemoryOffset = 120 * sizeof(BSTimerBucketView);
    for (int i = 0; i < 120; ++i) {
        g_pTimerHashTable[i].head = 0;
        g_pTimerHashTable[i].tail = 0;
    }
    g_pTimerEventArray = (BSTimerEvent_struct *)(g_pBSTimerMemory + g_pBSTimerMemoryOffset);
    g_pBSTimerMemoryOffset += 256 * sizeof(BSTimerEvent_struct);
    g_pFreeTimerEventHead = g_pTimerEventArray;
    for (int i = 254; i >= 0; --i) g_pTimerEventArray[i].next = &g_pTimerEventArray[i + 1];
    g_pTimerEventArray[255].next = 0;
    g_LastHashIndex = 0;
    g_CurrentTime = 0.0f;
}

void BSEndTimer() {
    g_pTimerHashTable = 0;
    g_pTimerEventArray = 0;
    g_pFreeTimerEventHead = 0;
}

void BSUpdateTimer(float dt) {
    int previous = (int)g_CurrentTime;
    g_CurrentTime += dt;
    int current = (int)g_CurrentTime;
    for (int i = previous + 1; i <= current; ++i) {
        if (++g_LastHashIndex == 120) g_LastHashIndex = 0;
        BSTimerBucketView *list = g_pTimerHashTable + g_LastHashIndex;
        BSTimerEvent_struct *event = list->head;
        BSTimerEvent_struct **link = &list->head;
        BSTimerEvent_struct *tail = 0;
        while (event) {
            BSTimerEvent_struct *next = event->next;
            if (!(event->time > g_CurrentTime)) {
                BSObjectTriggerEvent(event->object, event->eventNumber, event->context, 0, false);
                BSTimerRemoveTimerEvent(event, link);
            } else {
                tail = event;
                link = &tail->next;
            }
            event = next;
        }
        g_pTimerHashTable[g_LastHashIndex].tail = tail;
    }
}

void BSRegisterTimerEvent(int delay, unsigned short number, BSObject *object,
                         void *context, ETimerReplaceMethod replace) {
    switch (replace) {
    case TIMER_REPLACE_DUPLICATES:
        BSTimerRemoveDuplicateTimerInstances(object, number, delay);
        break;
    case TIMER_KEEP_EARLIER:
        if (!BSTimerRemoveLatterTimerInstances(object, number, delay)) {
            if (g_pMemBlockAllocator.DoWeOwnThisMemory(context))
                BSEventDecrimentReferenceCount(context);
            return;
        }
        break;
    case TIMER_APPEND:
        break;
    }
    int ownsEventMemory = 0;
    if (g_pMemBlockAllocator.DoWeOwnThisMemory(context)) ownsEventMemory = 1;
    if (ownsEventMemory) BSEventIncrimentReferenceCount(context);
    if (object->queueIdentity == 0xffffffff) {
        if (ownsEventMemory) BSEventDecrimentReferenceCount(context);
        return;
    }
    BSTimerEvent_struct *event = BSGetFreeTimerEvent();
    event->time = g_CurrentTime + delay;
    event->eventNumber = number;
    event->object = object;
    event->context = context;
    event->ownsEventMemory = ownsEventMemory;
    event->next = 0;
    int bucket = event->time % 120;
    if (g_pTimerHashTable[bucket].tail) g_pTimerHashTable[bucket].tail->next = event;
    g_pTimerHashTable[bucket].tail = event;
    if (!g_pTimerHashTable[bucket].head) g_pTimerHashTable[bucket].head = event;
}

void BSUnregisterTimerEvents(BSObject *object) {
    BSTimerRemoveTimerInstances(object);
}

BSTimerEvent_struct *BSGetFreeTimerEvent() {
    BSTimerEvent_struct *event = g_pFreeTimerEventHead;
    g_pFreeTimerEventHead = event->next;
    return event;
}

void BSTimerRemoveTimerEvent(BSTimerEvent_struct *event, BSTimerEvent_struct **link) {
    if (event->ownsEventMemory) BSEventDecrimentReferenceCount(event->context);
    *link = event->next;
    event->next = g_pFreeTimerEventHead;
    g_pFreeTimerEventHead = event;
}

void BSTimerRemoveDuplicateTimerInstances(BSObject *object, unsigned short number, int delay) {
    int first = (int)g_CurrentTime + 1;
    int last = first + 120;
    int bucket = g_LastHashIndex;
    for (int i = first; i <= last; ++i) {
        if (++bucket == 120) bucket = 0;
        BSTimerBucketView *list = g_pTimerHashTable + bucket;
        BSTimerEvent_struct *event = list->head;
        BSTimerEvent_struct **link = &list->head;
        BSTimerEvent_struct *tail = 0;
        while (event) {
            BSTimerEvent_struct *next = event->next;
            if (event->object == object && event->eventNumber == number) {
                BSTimerRemoveTimerEvent(event, link);
            } else {
                tail = event;
                link = &tail->next;
            }
            event = next;
        }
        g_pTimerHashTable[bucket].tail = tail;
    }
}

int BSTimerRemoveLatterTimerInstances(BSObject *object, unsigned short number, int delay) {
    int targetTime = g_CurrentTime + delay;
    int result = 1;
    int first = (int)g_CurrentTime + 1;
    int last = first + 120;
    int bucket = g_LastHashIndex;
    for (int i = first; i <= last; ++i) {
        if (++bucket == 120) bucket = 0;
        BSTimerBucketView *list = g_pTimerHashTable + bucket;
        BSTimerEvent_struct *event = list->head;
        BSTimerEvent_struct **link = &list->head;
        BSTimerEvent_struct *tail = 0;
        while (event) {
            BSTimerEvent_struct *next = event->next;
            if (event->object == object && event->eventNumber == number) {
                if (event->time > targetTime) BSTimerRemoveTimerEvent(event, link);
                else result = 0;
            } else {
                tail = event;
                link = &tail->next;
            }
            event = next;
        }
        g_pTimerHashTable[bucket].tail = tail;
    }
    return result;
}

void BSTimerRemoveTimerInstances(BSObject *object) {
    int first = (int)g_CurrentTime + 1;
    int last = first + 120;
    int bucket = g_LastHashIndex;
    for (int i = first; i <= last; ++i) {
        if (++bucket == 120) bucket = 0;
        BSTimerBucketView *list = g_pTimerHashTable + bucket;
        BSTimerEvent_struct *event = list->head;
        BSTimerEvent_struct **link = &list->head;
        BSTimerEvent_struct *tail = 0;
        while (event) {
            BSTimerEvent_struct *next = event->next;
            if (event->object == object) {
                BSTimerRemoveTimerEvent(event, link);
            } else {
                tail = event;
                link = &tail->next;
            }
            event = next;
        }
        g_pTimerHashTable[bucket].tail = tail;
    }
}

void BSCancelTimerEvent(unsigned short event, BSObject *object) {
    BSTimerRemoveDuplicateTimerInstances(object, event, -1);
}
