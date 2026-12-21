#include "ScriptRuntime.h"

static BSMessageQueueEntryView g_MessageQueue[1024];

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
