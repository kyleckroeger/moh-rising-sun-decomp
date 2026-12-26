// AI-assisted reconstruction from GR8E69 bsmachin.cpp. See docs/Script.md.
// BSExecuteThread is adapted from Frontline's bsmachin.cpp (CC0); docs/research/frontline-mid.md has the evidence.
// The compiler orders .bss by first declaration, so these come before ScriptRuntime.h declares four of them.
struct BSObject;
struct BSCode_StateTableEntry_struct;
struct BSMachineThread_struct;
struct BSMessageList;
int *g_piStackTop;
static void (*g_bocfOpCodeFuncs[33])();
int *g_piStackBase;
BSObject *g_pBSObject;
static int *g_piIP;
static int *g_piFrame;
static int g_iStopThread;
static int **g_piCodeBase;
static int *g_piGlobals;
static BSCode_StateTableEntry_struct **g_ppsteStateEntries;
BSMachineThread_struct *g_pbmtThread;
static void *g_pObj;
static BSMessageList *g_MessageList;
static BSMessageList *g_MessageListHead;
static unsigned char *g_pBSMachineMemory;
static int g_pBSMachineMemoryOffset;
static int g_iDefaultStackSize = 64;

#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "ScriptBuiltins.h"
#include "ScriptSystem.h"

void BSOpCodeFunc_BNE();
void BSOpCodeFunc_JMP();
void BSOpCodeFunc_ADD();
void BSOpCodeFunc_SUB();
void BSOpCodeFunc_DIV();
void BSOpCodeFunc_MULT();
void BSOpCodeFunc_NEG();
void BSOpCodeFunc_EQ();
void BSOpCodeFunc_NE();
void BSOpCodeFunc_LT();
void BSOpCodeFunc_GT();
void BSOpCodeFunc_LTE();
void BSOpCodeFunc_GTE();
void BSOpCodeFunc_AND();
void BSOpCodeFunc_OR();
void BSOpCodeFunc_NOT();
void BSOpCodeFunc_LW();
void BSOpCodeFunc_SW();
void BSOpCodeFunc_PUSH();
void BSOpCodeFunc_POP();
void BSOpCodeFunc_CAST();
void BSOpCodeFunc_FNCALL();
void BSOpCodeFunc_RETURN();
void BSOpCodeFunc_BREAK();
void BSOpCodeFunc_NEXTSTATE();
void BSOpCodeFunc_LG();
void BSOpCodeFunc_SG();
void BSOpCodeFunc_BIFNCALL();
void BSOpCodeFunc_LM();
void BSOpCodeFunc_SM();
void BSOpCodeFunc_LS();
void BSOpCodeFunc_GP();
void BSOpCodeFunc_TRACE();

// The signed argument occupies the high half of the instruction word.
static inline int BSInstructionArgument() {
    return static_cast<short>(*g_piIP >> 16);
}

int BSMachineGetMemoryRequirements() {
    return g_iDefaultStackSize * 4 + g_iBSMessageRegistrationListSize * sizeof(BSMessageList);
}

int BSInitMachine() {
    unsigned char *memory = (unsigned char *)BSUtilGetMemory(BSMachineGetMemoryRequirements(), 0);
    g_pBSMachineMemory = memory;
    g_iStopThread = 0;
    g_pBSMachineMemoryOffset = 0;
    g_pcClassList = 0;
    g_bocfOpCodeFuncs[0] = BSOpCodeFunc_BNE;
    g_bocfOpCodeFuncs[1] = BSOpCodeFunc_JMP;
    g_bocfOpCodeFuncs[2] = BSOpCodeFunc_ADD;
    g_bocfOpCodeFuncs[3] = BSOpCodeFunc_SUB;
    g_bocfOpCodeFuncs[4] = BSOpCodeFunc_DIV;
    g_bocfOpCodeFuncs[5] = BSOpCodeFunc_MULT;
    g_bocfOpCodeFuncs[6] = BSOpCodeFunc_NEG;
    g_bocfOpCodeFuncs[7] = BSOpCodeFunc_EQ;
    g_bocfOpCodeFuncs[30] = BSOpCodeFunc_NE;
    g_bocfOpCodeFuncs[8] = BSOpCodeFunc_LT;
    g_bocfOpCodeFuncs[9] = BSOpCodeFunc_GT;
    g_bocfOpCodeFuncs[10] = BSOpCodeFunc_LTE;
    g_bocfOpCodeFuncs[11] = BSOpCodeFunc_GTE;
    g_bocfOpCodeFuncs[12] = BSOpCodeFunc_AND;
    g_bocfOpCodeFuncs[13] = BSOpCodeFunc_OR;
    g_bocfOpCodeFuncs[14] = BSOpCodeFunc_NOT;
    g_bocfOpCodeFuncs[15] = BSOpCodeFunc_LW;
    g_bocfOpCodeFuncs[16] = BSOpCodeFunc_SW;
    g_bocfOpCodeFuncs[17] = BSOpCodeFunc_PUSH;
    g_bocfOpCodeFuncs[18] = BSOpCodeFunc_POP;
    g_bocfOpCodeFuncs[19] = BSOpCodeFunc_CAST;
    g_bocfOpCodeFuncs[20] = BSOpCodeFunc_FNCALL;
    g_bocfOpCodeFuncs[21] = BSOpCodeFunc_RETURN;
    g_bocfOpCodeFuncs[22] = BSOpCodeFunc_BREAK;
    g_bocfOpCodeFuncs[23] = BSOpCodeFunc_NEXTSTATE;
    g_bocfOpCodeFuncs[24] = BSOpCodeFunc_LG;
    g_bocfOpCodeFuncs[25] = BSOpCodeFunc_SG;
    g_bocfOpCodeFuncs[26] = BSOpCodeFunc_BIFNCALL;
    g_bocfOpCodeFuncs[27] = BSOpCodeFunc_LM;
    g_bocfOpCodeFuncs[28] = BSOpCodeFunc_SM;
    g_bocfOpCodeFuncs[29] = BSOpCodeFunc_GP;
    g_bocfOpCodeFuncs[31] = BSOpCodeFunc_TRACE;
    g_bocfOpCodeFuncs[32] = BSOpCodeFunc_LS;
    BSInitMessageFreeList();
    g_piStackBase = reinterpret_cast<int *>(g_pBSMachineMemory + g_pBSMachineMemoryOffset);
    g_pBSMachineMemoryOffset += g_iDefaultStackSize * 4;
    g_piStackTop = g_piStackBase;
    g_piFrame = g_piStackTop + 1;
    return 0;
}

int BSEndMachine() {
    BSClass_struct *current = g_pcClassList;
    while (current) {
        BSClass_struct *next = current->next;
        BSFileDeleteClass(current);
        current = next;
    }
    g_pcClassList = 0;
    return 0;
}

int BSCreateThread(BSObject *object, BSCode_struct *level, BSMachineThread_struct *thread, void *context) {
    thread->context = context;
    thread->flags = 0;
    thread->level = level;
    thread->stackTop = g_piStackTop + 1;
    thread->frame = thread->stackTop + 1;
    thread->stateId = level->initialState;
    thread->state = level->states[thread->stateId];
    unsigned int code = thread->state->code;
    thread->instruction = level->codeBases[code >> 24] + (code & 0x00ffffff);
    thread->messages = 0;
    int count = thread->state->messageCount;
    BSCode_MessageHandlerEntry_struct *message = thread->state->messages;
    for (int i = 0; i < count; ++i) {
        BSMessageRegistration_struct *registration;
        BSMessageRegistration_struct *handler = BSRegisterMessage(&message[i], object, thread->stateId, thread, &registration);
        BSMessageList *entry = BSMachineGetFreeMessageList();
        entry->next = thread->messages;
        entry->registration = registration;
        entry->handler = handler;
        entry->depth = thread->state->depth;
        entry->stateId = thread->stateId;
        thread->messages = entry;
    }
    BSExecuteThread(object, thread);
    return 0;
}

int BSDestroyThread(BSMachineThread_struct *thread) {
    BSMessageList *entry = thread->messages;
    while (entry) {
        BSMessageList *next = entry->next;
        BSMessageRemoveHandler(entry->handler);
        entry->next = g_MessageListHead;
        g_MessageListHead = entry;
        entry = next;
    }
    return 0;
}

int BSExecuteThread(BSObject *object, BSMachineThread_struct *thread) {
    BSObject *savedObject = g_pBSObject;
    BSMachineThread_struct *savedThread = g_pbmtThread;
    int **savedCodeBase;
    int *savedStackTop;
    int *savedFrame;
    int *savedIP;
    int *savedGlobals;
    int savedBIFIndex;
    BSCode_StateTableEntry_struct **savedStates;
    void *savedObj;

    g_pBSObject = object;
    savedCodeBase = g_piCodeBase;
    g_pbmtThread = thread;
    savedStackTop = g_piStackTop;
    savedFrame = g_piFrame;
    savedIP = g_piIP;
    g_piCodeBase = thread->level->codeBases;
    savedGlobals = g_piGlobals;
    g_piStackTop = thread->stackTop;
    savedBIFIndex = g_iCurrentBIFIndex;
    savedObj = g_pObj;
    g_piFrame = thread->frame;
    g_piIP = thread->instruction;
    savedStates = g_ppsteStateEntries;
    g_piGlobals = static_cast<int *>(thread->context);
    g_ppsteStateEntries = thread->level->states;
    if (object->gameObject)
        g_pObj = object->gameObject->GetSceneNode();
    else
        g_pObj = 0;
    g_iStopThread = 0;
    while (!g_iStopThread) {
        g_bocfOpCodeFuncs[*g_piIP & 0xff]();
    }
    thread->instruction = g_piIP;
    thread->flags &= ~1;
    g_piStackTop = savedStackTop;
    g_piIP = savedIP;
    g_piFrame = savedFrame;
    g_piCodeBase = savedCodeBase;
    g_iCurrentBIFIndex = savedBIFIndex;
    g_piGlobals = savedGlobals;
    g_ppsteStateEntries = savedStates;
    g_pbmtThread = savedThread;
    g_pObj = savedObj;
    g_pBSObject = savedObject;
    g_iStopThread = 0;
    return 0;
}

void BSOpCodeFunc_BNE() {
    if (*g_piStackTop)
        ++g_piIP;
    else
        g_piIP += BSInstructionArgument();
    --g_piStackTop;
}

void BSOpCodeFunc_JMP() {
    g_piIP += BSInstructionArgument();
}

void BSOpCodeFunc_ADD() {
    float result = 0.0f;
    switch (static_cast<unsigned short>(*g_piIP >> 16)) {
    case 0x0202:
        g_piStackTop[-1] = g_piStackTop[-1] + g_piStackTop[0];
        break;
    case 0x0203:
        result = *reinterpret_cast<float *>(g_piStackTop - 1)
            + static_cast<float>(g_piStackTop[0]);
        g_piStackTop[-1] = *reinterpret_cast<int *>(&result);
        break;
    case 0x0302:
        result = static_cast<float>(g_piStackTop[-1])
            + *reinterpret_cast<float *>(g_piStackTop);
        g_piStackTop[-1] = *reinterpret_cast<int *>(&result);
        break;
    case 0x0303:
        result = *reinterpret_cast<float *>(g_piStackTop - 1)
            + *reinterpret_cast<float *>(g_piStackTop);
        g_piStackTop[-1] = *reinterpret_cast<int *>(&result);
        break;
    default:
        g_piStackTop[-1] = 0;
        break;
    }
    --g_piStackTop;
    ++g_piIP;
}

void BSOpCodeFunc_SUB() {
    float result = 0.0f;
    switch (static_cast<unsigned short>(*g_piIP >> 16)) {
    case 0x0202:
        g_piStackTop[-1] = g_piStackTop[-1] - g_piStackTop[0];
        break;
    case 0x0203:
        result = *reinterpret_cast<float *>(g_piStackTop - 1)
            - static_cast<float>(g_piStackTop[0]);
        g_piStackTop[-1] = *reinterpret_cast<int *>(&result);
        break;
    case 0x0302:
        result = static_cast<float>(g_piStackTop[-1])
            - *reinterpret_cast<float *>(g_piStackTop);
        g_piStackTop[-1] = *reinterpret_cast<int *>(&result);
        break;
    case 0x0303:
        result = *reinterpret_cast<float *>(g_piStackTop - 1)
            - *reinterpret_cast<float *>(g_piStackTop);
        g_piStackTop[-1] = *reinterpret_cast<int *>(&result);
        break;
    default:
        g_piStackTop[-1] = 0;
        break;
    }
    --g_piStackTop;
    ++g_piIP;
}

void BSOpCodeFunc_DIV() {
    float result = 0.0f;
    switch (static_cast<unsigned short>(*g_piIP >> 16)) {
    case 0x0202:
        g_piStackTop[-1] = g_piStackTop[-1] / g_piStackTop[0];
        break;
    case 0x0203:
        result = *reinterpret_cast<float *>(g_piStackTop - 1)
            / static_cast<float>(g_piStackTop[0]);
        g_piStackTop[-1] = *reinterpret_cast<int *>(&result);
        break;
    case 0x0302:
        result = static_cast<float>(g_piStackTop[-1])
            / *reinterpret_cast<float *>(g_piStackTop);
        g_piStackTop[-1] = *reinterpret_cast<int *>(&result);
        break;
    case 0x0303:
        result = *reinterpret_cast<float *>(g_piStackTop - 1)
            / *reinterpret_cast<float *>(g_piStackTop);
        g_piStackTop[-1] = *reinterpret_cast<int *>(&result);
        break;
    default:
        g_piStackTop[-1] = 0;
        break;
    }
    --g_piStackTop;
    ++g_piIP;
}

void BSOpCodeFunc_MULT() {
    float result = 0.0f;
    switch (static_cast<unsigned short>(*g_piIP >> 16)) {
    case 0x0202:
        g_piStackTop[-1] = g_piStackTop[-1] * g_piStackTop[0];
        break;
    case 0x0203:
        result = *reinterpret_cast<float *>(g_piStackTop - 1)
            * static_cast<float>(g_piStackTop[0]);
        g_piStackTop[-1] = *reinterpret_cast<int *>(&result);
        break;
    case 0x0302:
        result = static_cast<float>(g_piStackTop[-1])
            * *reinterpret_cast<float *>(g_piStackTop);
        g_piStackTop[-1] = *reinterpret_cast<int *>(&result);
        break;
    case 0x0303:
        result = *reinterpret_cast<float *>(g_piStackTop - 1)
            * *reinterpret_cast<float *>(g_piStackTop);
        g_piStackTop[-1] = *reinterpret_cast<int *>(&result);
        break;
    default:
        g_piStackTop[-1] = 0;
        break;
    }
    --g_piStackTop;
    ++g_piIP;
}

void BSOpCodeFunc_NEG() {
    union {
        float value;
        int bits;
    } result;
    switch (static_cast<unsigned short>(*g_piIP >> 16)) {
    case 2:
        *g_piStackTop = -*g_piStackTop;
        break;
    case 3:
        result.value = -*reinterpret_cast<float *>(g_piStackTop);
        *g_piStackTop = result.bits;
        break;
    default:
        *g_piStackTop = 0;
        break;
    }
    ++g_piIP;
}

void BSOpCodeFunc_AND() {
    *reinterpret_cast<unsigned int *>(g_piStackTop - 1) =
        g_piStackTop[-1] && *g_piStackTop;
    --g_piStackTop;
    ++g_piIP;
}

void BSOpCodeFunc_OR() {
    *reinterpret_cast<unsigned int *>(g_piStackTop - 1) =
        g_piStackTop[-1] || *g_piStackTop;
    --g_piStackTop;
    ++g_piIP;
}

void BSOpCodeFunc_NOT() {
    *g_piStackTop = !*g_piStackTop;
    ++g_piIP;
}

void BSOpCodeFunc_GT() {
    switch (static_cast<unsigned short>(*g_piIP >> 16)) {
    case 0x0202:
        g_piStackTop[-1] = g_piStackTop[-1] > g_piStackTop[0];
        break;
    case 0x0203:
        g_piStackTop[-1] = *reinterpret_cast<float *>(g_piStackTop - 1) > static_cast<float>(g_piStackTop[0]);
        break;
    case 0x0302:
        g_piStackTop[-1] = static_cast<float>(g_piStackTop[-1]) > *reinterpret_cast<float *>(g_piStackTop);
        break;
    case 0x0303:
        g_piStackTop[-1] = *reinterpret_cast<float *>(g_piStackTop - 1) > *reinterpret_cast<float *>(g_piStackTop);
        break;
    default:
        g_piStackTop[-1] = 0;
        break;
    }
    --g_piStackTop;
    ++g_piIP;
}

void BSOpCodeFunc_GTE() {
    switch (static_cast<unsigned short>(*g_piIP >> 16)) {
    case 0x0202:
        g_piStackTop[-1] = g_piStackTop[-1] >= g_piStackTop[0];
        break;
    case 0x0203:
        g_piStackTop[-1] = *reinterpret_cast<float *>(g_piStackTop - 1) >= static_cast<float>(g_piStackTop[0]);
        break;
    case 0x0302:
        g_piStackTop[-1] = static_cast<float>(g_piStackTop[-1]) >= *reinterpret_cast<float *>(g_piStackTop);
        break;
    case 0x0303:
        g_piStackTop[-1] = *reinterpret_cast<float *>(g_piStackTop - 1) >= *reinterpret_cast<float *>(g_piStackTop);
        break;
    default:
        g_piStackTop[-1] = 0;
        break;
    }
    --g_piStackTop;
    ++g_piIP;
}

void BSOpCodeFunc_LT() {
    switch (static_cast<unsigned short>(*g_piIP >> 16)) {
    case 0x0202:
        g_piStackTop[-1] = g_piStackTop[-1] < g_piStackTop[0];
        break;
    case 0x0203:
        g_piStackTop[-1] = *reinterpret_cast<float *>(g_piStackTop - 1) < static_cast<float>(g_piStackTop[0]);
        break;
    case 0x0302:
        g_piStackTop[-1] = static_cast<float>(g_piStackTop[-1]) < *reinterpret_cast<float *>(g_piStackTop);
        break;
    case 0x0303:
        g_piStackTop[-1] = *reinterpret_cast<float *>(g_piStackTop - 1) < *reinterpret_cast<float *>(g_piStackTop);
        break;
    default:
        g_piStackTop[-1] = 0;
        break;
    }
    --g_piStackTop;
    ++g_piIP;
}

void BSOpCodeFunc_LTE() {
    switch (static_cast<unsigned short>(*g_piIP >> 16)) {
    case 0x0202:
        g_piStackTop[-1] = g_piStackTop[-1] <= g_piStackTop[0];
        break;
    case 0x0203:
        g_piStackTop[-1] = *reinterpret_cast<float *>(g_piStackTop - 1) <= static_cast<float>(g_piStackTop[0]);
        break;
    case 0x0302:
        g_piStackTop[-1] = static_cast<float>(g_piStackTop[-1]) <= *reinterpret_cast<float *>(g_piStackTop);
        break;
    case 0x0303:
        g_piStackTop[-1] = *reinterpret_cast<float *>(g_piStackTop - 1) <= *reinterpret_cast<float *>(g_piStackTop);
        break;
    default:
        g_piStackTop[-1] = 0;
        break;
    }
    --g_piStackTop;
    ++g_piIP;
}

void BSOpCodeFunc_EQ() {
    switch (static_cast<unsigned short>(*g_piIP >> 16)) {
    case 0x0202:
        g_piStackTop[-1] = g_piStackTop[-1] == g_piStackTop[0];
        break;
    case 0x0203:
        g_piStackTop[-1] = *reinterpret_cast<float *>(g_piStackTop - 1) == static_cast<float>(g_piStackTop[0]);
        break;
    case 0x0302:
        g_piStackTop[-1] = static_cast<float>(g_piStackTop[-1]) == *reinterpret_cast<float *>(g_piStackTop);
        break;
    case 0x0303:
        g_piStackTop[-1] = *reinterpret_cast<float *>(g_piStackTop - 1) == *reinterpret_cast<float *>(g_piStackTop);
        break;
    default:
        g_piStackTop[-1] = 0;
        break;
    }
    --g_piStackTop;
    ++g_piIP;
}

void BSOpCodeFunc_NE() {
    switch (static_cast<unsigned short>(*g_piIP >> 16)) {
    case 0x0202:
        g_piStackTop[-1] = g_piStackTop[-1] != g_piStackTop[0];
        break;
    case 0x0203:
        g_piStackTop[-1] = *reinterpret_cast<float *>(g_piStackTop - 1) != static_cast<float>(g_piStackTop[0]);
        break;
    case 0x0302:
        g_piStackTop[-1] = static_cast<float>(g_piStackTop[-1]) != *reinterpret_cast<float *>(g_piStackTop);
        break;
    case 0x0303:
        g_piStackTop[-1] = *reinterpret_cast<float *>(g_piStackTop - 1) != *reinterpret_cast<float *>(g_piStackTop);
        break;
    default:
        g_piStackTop[-1] = 0;
        break;
    }
    --g_piStackTop;
    ++g_piIP;
}

void BSOpCodeFunc_CAST() {
    union {
        float value;
        int bits;
    } result;
    int *top = g_piStackTop;
    switch (BSInstructionArgument()) {
    case 2:
        *top = static_cast<int>(*reinterpret_cast<float *>(top));
        break;
    case 3:
        result.value = static_cast<float>(*top);
        *top = result.bits;
        break;
    }
    ++g_piIP;
}

void BSOpCodeFunc_POP() {
    g_piStackTop -= BSInstructionArgument();
    ++g_piIP;
}

void BSOpCodeFunc_PUSH() {
    *++g_piStackTop = g_piIP[1];
    g_piIP += 2;
}

void BSOpCodeFunc_SW() {
    g_piFrame[BSInstructionArgument()] = *g_piStackTop--;
    ++g_piIP;
}

void BSOpCodeFunc_LW() {
    ++g_piStackTop;
    *g_piStackTop = g_piFrame[BSInstructionArgument()];
    ++g_piIP;
}

void BSOpCodeFunc_SG() {
    g_piGlobals[BSInstructionArgument()] = *g_piStackTop--;
    ++g_piIP;
}

void BSOpCodeFunc_LG() {
    ++g_piStackTop;
    *g_piStackTop = g_piGlobals[BSInstructionArgument()];
    ++g_piIP;
}

void BSOpCodeFunc_SM() {
    reinterpret_cast<int *>(*g_piStackTop)[BSInstructionArgument()] = g_piStackTop[-1];
    g_piStackTop -= 2;
    ++g_piIP;
}

void BSOpCodeFunc_LM() {
    *g_piStackTop = reinterpret_cast<int *>(*g_piStackTop)[BSInstructionArgument()];
    ++g_piIP;
}

void BSOpCodeFunc_LS() {
    int value = g_pBSObject->scriptClass->sharedValues[BSInstructionArgument()];
    *++g_piStackTop = value;
    ++g_piIP;
}

void BSOpCodeFunc_GP() {
    unsigned int instruction = *g_piIP;
    int field = (instruction >> 16) & 0xff;
    TriggerObject *object;
    if (instruction >> 24)
        object = reinterpret_cast<TriggerObject *>(g_piFrame[3]);
    else
        object = g_pBSObject->nativeObject;
    ++g_piStackTop;
    *g_piStackTop = object->GetLegacyField(field);
    ++g_piIP;
}

void BSOpCodeFunc_FNCALL() {
    int *previousTop = g_piStackTop;
    int argumentCount = reinterpret_cast<unsigned char *>(g_piIP)[1];
    g_piStackTop += 2;
    previousTop[1] = reinterpret_cast<int>(g_piFrame);
    previousTop[2] = reinterpret_cast<int>(g_piIP + 2);
    g_piFrame = previousTop - argumentCount + 1;
    unsigned int target = g_piIP[1];
    g_piIP = g_piCodeBase[target >> 24] + (target & 0x00ffffff);
}

void BSOpCodeFunc_BIFNCALL() {
    g_iCurrentBIFIndex = BSInstructionArgument();
    g_pBuiltInFunctions[g_iCurrentBIFIndex].function(&g_piStackTop, g_pObj);
    ++g_piIP;
}

void BSOpCodeFunc_RETURN() {
    int *previousFrame = g_piFrame;
    int *saved = previousFrame + reinterpret_cast<unsigned char *>(g_piIP)[0];
    g_piFrame = reinterpret_cast<int *>(saved[0]);
    if (reinterpret_cast<unsigned char *>(g_piIP)[1]) {
        int *previousTop = g_piStackTop;
        g_piStackTop = previousFrame;
        *g_piStackTop = *previousTop;
    } else {
        g_piStackTop = previousFrame - 1;
    }
    g_piIP = reinterpret_cast<int *>(saved[1]);
}

void BSOpCodeFunc_BREAK() {
    g_iStopThread = 1;
    g_piIP += BSInstructionArgument();
}

void BSOpCodeFunc_TRACE() {
    ++g_piIP;
}

void BSOpCodeFunc_NEXTSTATE() {
    BSMachineThread_struct *thread = g_pbmtThread;
    int nextState = static_cast<unsigned short>(*g_piStackTop);
    unsigned int depth = g_ppsteStateEntries[nextState]->depth;
    int registerMessages = 1;
    int foundExit = 0;
    int leaveStates = depth <= g_ppsteStateEntries[thread->stateId]->depth;
    BSCode_EventHandlerEntry_struct *event = 0;
    BSCode_StateTableEntry_struct **states = thread->level->states;
    if (!(thread->flags & 1) && leaveStates) {
        int state = thread->stateId;
        BSCode_StateTableEntry_struct *stateEntry;
        while (state != 0xffff && !foundExit
                && (stateEntry = states[state])->depth >= depth) {
            int eventCount = stateEntry->eventCount;
            event = stateEntry->events;
            for (int i = 0; i < eventCount; ++event, ++i) {
                if (event->eventNumber == 1) {
                    if (event->flags & 1)
                        foundExit = 1;
                    break;
                }
                if (event->eventNumber > 1)
                    break;
            }
            state = states[state]->parent;
        }
    }
    if (!foundExit) {
        thread->flags &= ~1;
        if (thread->stateId != nextState) {
            if (leaveStates) {
                BSMessageList **link = &thread->messages;
                BSMessageList *entry = thread->messages;
                while (entry) {
                    BSMessageList *next = entry->next;
                    if (entry->depth > depth
                            || (entry->depth == depth && entry->stateId != nextState)) {
                        *link = next;
                        BSMessageRemoveHandler(entry->handler);
                        entry->next = g_MessageListHead;
                        g_MessageListHead = entry;
                        if (entry->registration)
                            entry->registration->flags &= ~2;
                    } else {
                        if (entry->stateId == nextState)
                            registerMessages = 0;
                        link = &entry->next;
                    }
                    entry = next;
                }
            } else {
                registerMessages = 1;
            }
            thread->stateId = nextState;
            thread->state = g_ppsteStateEntries[nextState];
            if (registerMessages) {
                BSCode_MessageHandlerEntry_struct *message = thread->state->messages;
                int count = thread->state->messageCount;
                for (int i = 0; i < count; ++i) {
                    BSMessageRegistration_struct *registration;
                    BSMessageRegistration_struct *handler = BSRegisterMessage(
                        &message[i], g_pBSObject, nextState, thread, &registration);
                    BSMessageList *entry = BSMachineGetFreeMessageList();
                    entry->next = thread->messages;
                    entry->registration = registration;
                    entry->handler = handler;
                    entry->depth = depth;
                    entry->stateId = nextState;
                    thread->messages = entry;
                }
            }
        }
        unsigned int code = thread->state->code;
        g_piIP = g_piCodeBase[code >> 24] + (code & 0x00ffffff);
        g_piStackTop = g_piFrame - 1;
    } else {
        thread->flags |= 1;
        g_piStackTop = g_piFrame + 1;
        unsigned int code = event->code;
        *reinterpret_cast<unsigned int *>(g_piStackTop - 1) = nextState;
        *reinterpret_cast<BSObject **>(g_piStackTop) = g_pBSObject;
        g_piIP = g_piCodeBase[code >> 24] + (code & 0x00ffffff);
    }
}

int BSInitMessageFreeList() {
    g_MessageList = reinterpret_cast<BSMessageList *>(g_pBSMachineMemory + g_pBSMachineMemoryOffset);
    g_pBSMachineMemoryOffset += g_iBSMessageRegistrationListSize * sizeof(BSMessageList);
    for (int i = 0; i < g_iBSMessageRegistrationListSize - 1; ++i)
        g_MessageList[i].next = &g_MessageList[i + 1];
    g_MessageList[g_iBSMessageRegistrationListSize - 1].next = 0;
    g_MessageListHead = g_MessageList;
    return 0;
}

BSMessageList *BSMachineGetFreeMessageList() {
    BSMessageList *entry = g_MessageListHead;
    if (entry)
        g_MessageListHead = entry->next;
    return entry;
}

unsigned char BSGetThreadIndex(BSMachineThread_struct *thread, BSObject *object) {
    for (int i = 0; i < object->scriptClass->levelCount; ++i)
        if (&object->threads[i] == thread)
            return i;
    return 0;
}

BSMachineThread_struct *BSGetThreadByIndex(unsigned char index, BSObject *object) {
    return &object->threads[index];
}
