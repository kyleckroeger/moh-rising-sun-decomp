// Codex-assisted adaptation from Frontline src/game/bsutil.cpp (CC0).
// See docs/research/frontline-scripts.md for GR8E69 differences.
#include "MemStack.h"
#include "ScriptPool.h"
#include "Toilet.h"
#include <stdio.h>

struct BSClass_struct;
extern BSClass_struct *g_pcClassList;
extern int g_iBSMessageRegistrationListSize;
extern BSUtilObjectInstanceMemoryAllocator g_pMemAllocators[4];
extern MemStack *g_pScriptMemStack;
extern unsigned char *g_pScriptMemory;
extern int g_memSize, g_memOffset;

extern "C" void *DWI_allocalign(const char *, unsigned int, int, int);
extern "C" int MEM_largestunused(int);
extern "C" int MEM_totalunused(int);
void BSFreeAllBSObject();
void *BSUtilGetMemory(int, int);
void DebugMsg(const char *, ...);
void BSUtilPreLoadScriptCallback(LevelFileContentsStruct_ *);
void TLT_InitResourceType(void (*)(LevelFileContentsStruct_ *), TLTResourceID);
void LoadPropertyAndPBSPData(bool);
int BSEventGetMemoryRequirements();
int BSFileGetMemoryRequirements();
int BSMachineGetMemoryRequirements();
int BSMessageGetMemoryRequirements();
int BSObjectGetMemoryRequirements();
int BSScheduleGetMemoryRequirements();
int BSTimerGetMemoryRequirements();
int CreateObjectGetMemoryRequirements();
int BSInitFile();
int BSInitMachine();
int BSInitEvent();
int BSInitMessage();
int BSResetBIFuncs();
int BSInitBIFuncs();
int BSInitBSObject();
void BSInitTimer();
void BSInitSchedule();
void InitObjectCreators();

// Each pool advances to the next 16-byte boundary even when already aligned.
static inline int NextBoundary(int size) {
    int tail = (size & 15) - 16;
    return size - tail;
}

void BSUtilInitScriptingSystem(bool reset) {
    if (reset) {
        BSFreeAllBSObject();
        delete g_pScriptMemStack;
        g_pScriptMemStack = 0;
    }
    LevelFileContentsStruct_ *level = TLT_FindNextResourceByType((TLTResourceID)27, 0);
    g_iBSMessageRegistrationListSize = level->data[69]->value;
    if (g_iBSMessageRegistrationListSize <= 0)
        g_iBSMessageRegistrationListSize = 4000;
    int requested = BSEventGetMemoryRequirements();
    int size = NextBoundary(requested);
    requested = BSFileGetMemoryRequirements();
    size += NextBoundary(requested);
    requested = BSMachineGetMemoryRequirements();
    size += NextBoundary(requested);
    requested = BSMessageGetMemoryRequirements();
    size += NextBoundary(requested);
    requested = BSObjectGetMemoryRequirements();
    size += NextBoundary(requested);
    requested = BSScheduleGetMemoryRequirements();
    size += NextBoundary(requested);
    requested = BSTimerGetMemoryRequirements();
    size += NextBoundary(requested);
    requested = CreateObjectGetMemoryRequirements();
    size += NextBoundary(requested);
    int small = g_pMemAllocators[0].ComputeNeededSize(68, 50, 0);
    int medium = g_pMemAllocators[1].ComputeNeededSize(128, 50, 0);
    int large = g_pMemAllocators[2].ComputeNeededSize(320, 100, 0);
    int largest = g_pMemAllocators[3].ComputeNeededSize(600, 28, 0);
    size += small + medium + large + largest;
    g_memOffset = 0;
    g_memSize = size;
    if (!reset) {
        g_pScriptMemory = (unsigned char *)DWI_allocalign("source/ai_script/bsutil.cpp:424", size, 16, 1024);
        if (!g_pScriptMemory) {
            // The original reports total unused memory in both outer fields.
            int block = MEM_largestunused(0);
            int unused = MEM_totalunused(0);
            printf("Requested %d, largest block == %d (%d)", unused, block, unused);
        }
    }
    void *memory;
    memory = BSUtilGetMemory(small, 0);
    if (!memory)
        printf("Requested %d, largest block == %d", small, MEM_largestunused(0));
    g_pMemAllocators[0].Init(memory, 68, 50, 0);
    memory = BSUtilGetMemory(medium, 0);
    if (!memory)
        printf("Requested %d, largest block == %d", medium, MEM_largestunused(0));
    g_pMemAllocators[1].Init(memory, 128, 50, 0);
    memory = BSUtilGetMemory(large, 0);
    if (!memory)
        printf("Requested %d, largest block == %d", large, MEM_largestunused(0));
    g_pMemAllocators[2].Init(memory, 320, 100, 0);
    memory = BSUtilGetMemory(largest, 0);
    if (!memory)
        printf("Requested %d, largest block == %d", largest, MEM_largestunused(0));
    g_pMemAllocators[3].Init(memory, 600, 28, 0);
    BSClass_struct *classList = g_pcClassList;
    DebugMsg("INIT:  BSFile\n");
    BSInitFile();
    DebugMsg("INIT:  BSMachine\n");
    BSInitMachine();
    DebugMsg("INIT:  BSEvent\n");
    BSInitEvent();
    DebugMsg("INIT:  BSMessage\n");
    BSInitMessage();
    DebugMsg("INIT:  BSBIFunc\n");
    if (reset)
        BSResetBIFuncs();
    else
        BSInitBIFuncs();
    DebugMsg("INIT:  BSObject\n");
    BSInitBSObject();
    DebugMsg("INIT:  BSTimer\n");
    BSInitTimer();
    DebugMsg("INIT:  BSSchedule\n");
    BSInitSchedule();
    DebugMsg("INIT:  BSObjCreate\n");
    InitObjectCreators();
    if (reset)
        g_pcClassList = classList;
    else
        TLT_InitResourceType(BSUtilPreLoadScriptCallback, (TLTResourceID)9);
    LoadPropertyAndPBSPData(reset);
}
