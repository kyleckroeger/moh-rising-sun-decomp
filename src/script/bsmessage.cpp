// AI-assisted reconstruction from GR8E69 bsmessage.cpp. See docs/Script.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "AITargeting.h"
#include "SceneNode.h"
#include "ScriptMessageMap.h"
#include "ScriptSystem.h"

BSMessageEventMap g_message_to_event_map;
int g_iBSMessageRegistrationListSize;
static BSMessageQueueEntryView g_MessageQueue[1024];
static int g_MessageQueueHead = 0;
static int g_MessageQueueTail = 0;
static BSMessageRegistration_struct **g_MessageRegistrationArray;
static BSMessageRegistration_struct *g_MessageRegistrationFreeList;
static BSMessageRegistration_struct *g_MessageRegistrationFreeListHead;
static unsigned char *g_pBSMessageMemory;
static int g_pBSMessageMemoryOffset;

int BSMessageGetMemoryRequirements() {
    return g_iBSMessageRegistrationListSize * sizeof(BSMessageRegistration_struct) + 1776;
}

int BSInitMessage() {
    g_pBSMessageMemory = static_cast<unsigned char *>(
        BSUtilGetMemory(BSMessageGetMemoryRequirements(), 0));
    g_pBSMessageMemoryOffset = 0;
    g_MessageQueueHead = 0;
    g_MessageQueueTail = 0;
    BSInitMessageRegistrationArray();
    BSInitMessageRegistrationFreeList();
    g_message_to_event_map.clear();
    return 0;
}

int BSEndMessage() {
    g_message_to_event_map.clear();
    g_MessageRegistrationArray = 0;
    g_MessageRegistrationFreeList = 0;
    return 0;
}

BSMessageRegistration_struct *BSRegisterMessage(
    BSCode_MessageHandlerEntry_struct *message, BSObject *object, unsigned short state,
    BSMachineThread_struct *thread, BSMessageRegistration_struct **associated) {
    *associated = 0;
    if (message->flags & 1) {
        BSMessageRegistration_struct *entry = g_MessageRegistrationArray[message->messageId];
        while (entry) {
            BSObject *registeredObject = BSGetObjectByIndex(entry->objectIndex);
            BSCode_MessageHandlerEntry_struct *registeredMessage = entry->message;
            BSMachineThread_struct *registeredThread = BSGetThreadByIndex(entry->threadIndex, registeredObject);
            if (thread == registeredThread && message->matchValue == registeredMessage->matchValue
                    && message->matchKind == registeredMessage->matchKind) {
                if (message->code == registeredMessage->code)
                    return entry;
                entry->flags |= 2;
                *associated = entry;
                break;
            }
            entry = BSGetMessageHandlerByIndex(entry->nextIndex);
        }
    }
    BSMessageRegistration_struct *entry = BSMessageGetFreeRegistration();
    if (!entry)
        return 0;
    entry->objectIndex = BSGetIndexByObject(object);
    entry->threadIndex = BSGetThreadIndex(thread, object);
    entry->stateId = state;
    entry->flags = 0;
    entry->message = message;
    if (message->flags & 1) {
        entry->nextIndex = BSGetMessageHandlerIndex(g_MessageRegistrationArray[message->messageId]);
        entry->previousIndex = -1;
        g_MessageRegistrationArray[message->messageId] = entry;
        if (entry->nextIndex != -1) {
            BSMessageRegistration_struct *next = BSGetMessageHandlerByIndex(entry->nextIndex);
            next->previousIndex = BSGetMessageHandlerIndex(entry);
        }
    } else {
        entry->nextIndex = -1;
        entry->previousIndex = -1;
    }
    return entry;
}

void BSRegisterMessageToEvent(unsigned short event, unsigned short message, BSObject *object) {
    BSMessageToEventRecord record;
    record.object = object;
    record.event = event;
    g_message_to_event_map.insert(_STL::make_pair(message, record));
}

void BSUnregisterMessageToEvent(unsigned short event, unsigned short message, BSObject *object) {
    BSMessageEventMap::iterator it;
    it = g_message_to_event_map.find(message);
    if (it != g_message_to_event_map.end()) {
        // Preserve the original scan: it does not recheck end() after increment.
        while (it->first == message) {
            if (it->second.event == event && it->second.object == object) {
                g_message_to_event_map.erase(it);
                break;
            }
            ++it;
        }
    }
}

int BSSendMessage(unsigned short message, BSObject *sender, TriggerObject *nativeObject, BSObject *target, void *context) {
    BSMessageEventMap::iterator it;
    it = g_message_to_event_map.find(message);
    if (it != g_message_to_event_map.end()) {
        // The original loop does not recheck end() after incrementing.
        while (it->first == message) {
            if (BSMessageAreInSameGroup(it->second.object, sender))
                BSObjectTriggerEvent(it->second.object, it->second.event, context, sender, false);
            ++it;
        }
    }

    TriggerObject *source = nativeObject;
    if (sender) source = sender->nativeObject;
    BSMessageRegistration_struct *entry = g_MessageRegistrationArray[message];
    while (entry) {
        BSObject *receiver = BSGetObjectByIndex(entry->objectIndex);
        if (!(entry->flags & 2) && receiver->queueIdentity != ~0U) {
            int matches = 0;
            BSCode_MessageHandlerEntry_struct *handler = entry->message;
            switch ((signed char)handler->matchKind) {
            case -1: break;
            case 1:
                // The low halfword is a selector; original enum names are unknown.
                switch (handler->matchValue & 0xffffU) {
                case 1:
                    if (receiver == sender) matches = 1;
                    break;
                case 2:
                    if (receiver->nativeObject->scriptObject == sender) matches = 1;
                    break;
                case 3:
                    if (source && source->scriptObject == receiver && receiver != sender) matches = 1;
                    break;
                case 4: {
                    CAITargeting *targeting = &receiver->gameObject->GetSceneNode()->GetAIObject()->targeting;
                    if (sender == targeting->GetTarget().scriptObject ||
                        (targeting->GetTarget().aiObject && sender == targeting->GetTarget().aiObject->scriptObject))
                        matches = 1;
                    break;
                }
                case 5:
                    if (receiver->nativeObject && sender->nativeObject) {
                        int id = receiver->nativeObject->GetID();
                        if (id == sender->nativeObject->GetID() && id) matches = 1;
                    }
                    break;
                }
                break;
            case 0: matches = 1; break;
            case 4:
                switch (handler->matchValue & 0xffffU) {
                case 1:
                    if (receiver == target) matches = 1;
                    break;
                case 2: break;
                case 3:
                    if (target && target->nativeObject->scriptObject == receiver) matches = 1;
                    break;
                }
                break;
            case 2: matches = BSMessageIsGroupMember(source, handler->matchValue); break;
            case 3: matches = BSMessageIsGroupCategoryMember(source, receiver->nativeObject, handler->matchValue); break;
            }
            if (matches) BSMessageQueueMessage(sender, target, source, entry, context);
        }
        entry = BSGetMessageHandlerByIndex(entry->nextIndex);
    }
    return 0;
}

void BSMessageRemoveHandler(BSMessageRegistration_struct *entry) {
    if (entry->message->flags & 1) {
        if (entry->previousIndex != -1)
            BSGetMessageHandlerByIndex(entry->previousIndex)->nextIndex = entry->nextIndex;
        else
            g_MessageRegistrationArray[entry->message->messageId] =
                BSGetMessageHandlerByIndex(entry->nextIndex);
        if (entry->nextIndex != -1)
            BSGetMessageHandlerByIndex(entry->nextIndex)->previousIndex = entry->previousIndex;
    }
    entry->nextIndex = BSGetMessageHandlerIndex(g_MessageRegistrationFreeListHead);
    g_MessageRegistrationFreeListHead = entry;
}

int BSProcessMessages(int limit) {
    int i = 0;
    int count = g_MessageQueueTail - g_MessageQueueHead;
    if (count < 0) count += 1024;
    if (count > limit) count = limit;
    while (i < count) {
        ++i;
        BSEventCurrentlyProcessingMessages(true);
        BSMessageProcessSingleMessageInQueue();
        BSEventCurrentlyProcessingMessages(false);
        BSEventProcessImmediateEvents();
    }
    return 0;
}

int BSInitMessageRegistrationArray() {
    g_MessageRegistrationArray = reinterpret_cast<BSMessageRegistration_struct **>(
        g_pBSMessageMemory + g_pBSMessageMemoryOffset);
    g_pBSMessageMemoryOffset += 444 * sizeof(BSMessageRegistration_struct *);
    for (int i = 443; i >= 0; --i) g_MessageRegistrationArray[i] = 0;
    return 0;
}

int BSInitMessageRegistrationFreeList() {
    g_MessageRegistrationFreeList = reinterpret_cast<BSMessageRegistration_struct *>(
        g_pBSMessageMemory + g_pBSMessageMemoryOffset);
    g_pBSMessageMemoryOffset += g_iBSMessageRegistrationListSize * sizeof(BSMessageRegistration_struct);
    for (int i = 0; i < g_iBSMessageRegistrationListSize - 1; ++i)
        g_MessageRegistrationFreeList[i].nextIndex = i + 1;
    g_MessageRegistrationFreeList[g_iBSMessageRegistrationListSize - 1].nextIndex = -1;
    g_MessageRegistrationFreeListHead = g_MessageRegistrationFreeList;
    return 0;
}

BSMessageRegistration_struct *BSMessageGetFreeRegistration() {
    BSMessageRegistration_struct *entry = g_MessageRegistrationFreeListHead;
    g_MessageRegistrationFreeListHead = BSGetMessageHandlerByIndex(entry->nextIndex);
    return entry;
}

int BSMessageQueueMessage(BSObject *sender, BSObject *target, TriggerObject *nativeObject, BSMessageRegistration_struct *registration, void *context) {
    int next = g_MessageQueueTail + 1;
    if (next < 1024 ? g_MessageQueueHead == next : g_MessageQueueHead == 0)
        return 12;
    BSMessageQueueEntryView *entry = &g_MessageQueue[g_MessageQueueTail];
    BSObject *receiver = BSGetObjectByIndex(registration->objectIndex);
    entry->sender = sender;
    entry->target = target;
    entry->nativeObject = nativeObject;
    entry->receiver = receiver;
    entry->thread = BSGetThreadByIndex(registration->threadIndex, receiver);
    entry->context = context;
    entry->message = registration->message;
    entry->receiverIdentity = receiver->queueIdentity;
    entry->stateId = registration->stateId;
    g_MessageQueueTail = g_MessageQueueTail + 1 < 1024 ? g_MessageQueueTail + 1 : 0;
    return 0;
}

void BSMessageProcessSingleMessageInQueue() {
    BSMessageQueueEntryView *entry = &g_MessageQueue[g_MessageQueueHead];
    g_MessageQueueHead = g_MessageQueueHead + 1 < 1024 ? g_MessageQueueHead + 1 : 0;
    if (entry->receiverIdentity == entry->receiver->queueIdentity) {
        BSMessageListView *current = FindCurrentMessageListEntry(entry->thread, entry->message);
        int execute = 0;
        if (current) {
            if (current->stateId != entry->stateId) execute = (current->handler->message->flags >> 1) & 1;
            else execute = 1;
        }
        if (execute) BSMessageExecuteHandler(current->handler, entry->sender, entry->target, entry->nativeObject, entry->context);
    }
}

void BSMessageExecuteHandler(BSMessageRegistration_struct *registration, BSObject *sender, BSObject *target, TriggerObject *nativeObject, void *context) {
    BSObject *receiver = BSGetObjectByIndex(registration->objectIndex);
    BSMachineThread_struct *thread = BSGetThreadByIndex(registration->threadIndex, receiver);
    thread->stackTop = g_piStackTop + 2;
    thread->frame = thread->stackTop;
    *reinterpret_cast<void **>(thread->stackTop) = context;
    *reinterpret_cast<BSObject **>(thread->stackTop + 1) = sender;
    *reinterpret_cast<BSObject **>(thread->stackTop + 2) = target;
    *reinterpret_cast<TriggerObject **>(thread->stackTop + 3) = nativeObject;
    thread->stackTop += 3;
    unsigned int code = registration->message->code;
    thread->instruction = thread->level->codeBases[code >> 24] + (code & 0x00ffffff);
    BSExecuteThread(receiver, thread);
}

int BSMessageIsGroupMember(TriggerObject *object, unsigned int match) {
    if (!object) return 0;
    unsigned int group = match >> 16;
    FlexPropList *list = object->GetList("Group");
    if (list) {
        int count = list->count;
        for (int i = 0; i < count; ++i)
            if ((list->values[i] & 255) == group) return 1;
    }
    return 0;
}

int BSMessageAreInSameGroup(BSObject *first, BSObject *second) {
    if (!first || !second) return 0;
    FlexPropList *a = first->nativeObject->GetList("Group");
    FlexPropList *b = second->nativeObject->GetList("Group");
    if (a && b) {
        int ac = a->count;
        int bc = b->count;
        for (int i = 0; i < ac; ++i) {
            int *value = &a->values[i];
            for (int j = 0; j < bc; ++j)
                if (*value == b->values[j]) return 1;
        }
    }
    return 0;
}

int BSMessageIsGroupCategoryMember(TriggerObject *first, TriggerObject *second, unsigned int match) {
    if (!first || !second) return 0;
    FlexPropList *a = first->GetList("Group");
    FlexPropList *b = second->GetList("Group");
    if (a && b) {
        int ac = a->count;
        int bc = b->count;
        unsigned int category = match >> 16;
        for (int i = 0; i < ac; ++i) {
            int av = a->values[i];
            if ((av >> 16) == category) {
                for (int j = 0; j < bc; ++j) {
                    int bv = b->values[j];
                    if ((bv >> 16) == category && av == bv) return 1;
                }
            }
        }
    }
    return 0;
}

BSMessageListView *FindCurrentMessageListEntry(BSMachineThread_struct *thread, BSCode_MessageHandlerEntry_struct *message) {
    BSMessageListView *entry = thread->messages;
    while (entry) {
        BSCode_MessageHandlerEntry_struct *current = entry->handler->message;
        if (current->flags & 4) return 0;
        if (current->messageId == message->messageId && current->matchValue == message->matchValue && current->matchKind == message->matchKind)
            return entry;
        entry = entry->next;
    }
    return 0;
}

BSMessageRegistration_struct *BSGetMessageHandlerByIndex(short index) {
    if (index == -1)
        return 0;
    return &g_MessageRegistrationFreeList[index];
}

short BSGetMessageHandlerIndex(BSMessageRegistration_struct *entry) {
    if (!entry)
        return -1;
    return entry - g_MessageRegistrationFreeList;
}
