// AI-assisted reconstruction from GR8E69 bsutil.cpp. See docs/Script.md.
// BSUtilInitScriptingSystem is adapted from Frontline's bsutil.cpp (CC0); docs/research/frontline-scripts.md lists the differences.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "CRC.h"
#include "MemStack.h"
#include "PropertyData.h"
#include "ScriptSystem.h"
#include "Toilet.h"
#include <stdio.h>
#include <string.h>

extern "C" int MEM_largestunused(int);
extern "C" int MEM_totalunused(int);
void DebugMsg(const char *, ...);
void FreePropertyMemory();
void TLT_InitResourceType(void (*)(LevelFileContentsStruct_ *), TLTResourceID);
void UpdateProximityTriggerStatus();
void BSUtilPreLoadScriptCallback(LevelFileContentsStruct_ *);

// Script objects' threads and variables come from this stack while the level starts.
static MemStack *g_pScriptMemStack = 0;
static unsigned char *g_pScriptMemory = 0;
static int g_memOffset = 0;
static int g_memSize = 0;
static EScriptSystemState g_script_system_state = (EScriptSystemState)0;
static BSUtilObjectInstanceMemoryAllocator g_pMemAllocators[4];

int BSUtilObjectInstanceMemoryAllocator::ComputeElementSize(int size, int alignment) {
    size += 4;
    if (alignment) {
        int remainder = size & (alignment - 1);
        if (remainder) size += alignment - remainder;
    }
    return size;
}

int BSUtilObjectInstanceMemoryAllocator::ComputeNeededSize(int size, int count, int alignment) {
    int total = ComputeElementSize(size, alignment) * count;
    return total + (16 - (total & 15));
}

void BSUtilObjectInstanceMemoryAllocator::Init(void *memory, int size, int count, int alignment) {
    base = (int *)memory;
    elementCount = count;
    payloadWords = size >> 2;
    strideWords = ComputeElementSize(size, alignment) >> 2;
    allocatedCount = 0;
    totalWords = ComputeNeededSize(size, count, alignment) >> 2;
    MakeHeap();
}

void *BSUtilObjectInstanceMemoryAllocator::GetFreeElement(bool) {
    if (allocatedCount < elementCount) {
        int *result = freeHead;
        freeHead = (int *)result[payloadWords];
        ++allocatedCount;
        return result;
    }
    return 0;
}

void BSUtilObjectInstanceMemoryAllocator::FreeElement(void *memory) {
    ((int *)memory)[payloadWords] = (int)freeHead;
    freeHead = (int *)memory;
    --allocatedCount;
}

void BSUtilObjectInstanceMemoryAllocator::MakeHeap() {
    int *link = base + payloadWords;
    int step = strideWords - payloadWords;
    for (int i = 0; i < elementCount - 1; ++i) {
        *link = (int)(link + step);
        link += strideWords;
    }
    *link = 0;
    freeHead = base;
}

int BSUtilObjectInstanceMemoryAllocator::DoWeOwnThisMemory(void *memory) {
    int offset = (char *)memory - (char *)base;
    return memory >= base && memory < base + totalWords && offset % (strideWords * 4) == 0;
}

int BSUtilObjectInstanceMemoryAllocator::GetIndexOfObject(void *memory) {
    return ((char *)memory - (char *)base) / strideWords;
}

void *BSUtilObjectInstanceMemoryAllocator::GetObjectByIndex(int index) {
    return (char *)base + index * strideWords;
}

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

void BSUtilShutdownScriptingSystem() {
    BSFreeAllBSObject();
    ShutdownObjectCreators();
    BSCleanUpBIFuncs();
    BSEndTimer();
    BSEndSchedule();
    BSEndMessage();
    BSEndEvent();
    BSEndMachine();
    BSEndFile();
    FreePropertyMemory();
    DWI_free(g_pScriptMemory);
    g_pScriptMemory = 0;
    g_memOffset = 0;
    g_memSize = 0;
    delete g_pScriptMemStack;
    g_pScriptMemStack = 0;
}

void BSUtilUpdate(float delta) {
    // Preserve the comparison direction: unordered values also select the cap.
    if (!(delta <= 6.0f)) delta = 6.0f;
    BSEventProcessEvents(256);
    BSProcessMessages(1024);
    BSUpdateBIFuncs();
    BSUpdateTimer(delta);
    UpdateProximityTriggerStatus();
    UpdateObjectCreation();
}

void *BSUtilGetMemory(int size, int alignment) {
    int offset = g_memOffset;
    if (alignment) {
        offset += alignment - (offset & (alignment - 1));
    }
    g_memOffset = offset + size;
    return g_pScriptMemory + offset;
}

void *BSUtilGetObjectInstanceMemory(BSClass_struct *scriptClass) {
    int size = scriptClass->instanceMemorySize;
    if (g_script_system_state == SCRIPT_SYSTEM_STARTUP) {
        return g_pScriptMemStack->Alloc(size, 4);
    }
    for (int i = 0; i < 4; ++i) {
        if (g_pMemAllocators[i].PayloadSize() >= size) {
            void *memory = g_pMemAllocators[i].GetFreeElement(false);
            if (memory) return memory;
        }
    }
    return 0;
}

void BSUtilFreeObjectInstanceMemory(void *memory) {
    for (int i = 0; i < 4; ++i) {
        if (g_pMemAllocators[i].DoWeOwnThisMemory(memory)) {
            g_pMemAllocators[i].FreeElement(memory);
            return;
        }
    }
}

int BSUtilComputeClassMemoryRequirements(BSClass_struct *scriptClass) {
    int size = 0;
    for (int i = 0; i < scriptClass->levelCount; ++i) {
        size += sizeof(BSMachineThread_struct);
        size += scriptClass->levels[i].contextWordCount * 4;
    }
    return size;
}

void BSUtilPreLoadScriptCallback(LevelFileContentsStruct_ *contents) {
    char name[64];
    BSClass_struct *cls;
    strcpy(name, (const char *)contents->data[0]->value);
    name[strlen(name) - 4] = 0;
    BSFileGetClass(name, &cls);
}

void LoadPropertyAndPBSPData(bool reset) {
    LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)7, 0);
    char *properties = (char *)resource->data[0]->value;
    resource = TLT_FindNextResourceByType((TLTResourceID)6, 0);
    char *tree = (char *)resource->data[0]->value;
    LoadPropBSPTree(tree, reset);
    LoadPropertyBPD(properties, reset);
}

void BSUtilSetScriptingSystemState(EScriptSystemState state) { g_script_system_state = state; }
EScriptSystemState BSUtilGetScriptingSystemState() { return g_script_system_state; }

// Stand-in: the linker removed an unused function between BSUtilUpdate and here. Only its constant is left in .rodata,
// so its name, place and purpose are unknown.
static float RemovedFunction() { return 1.0f; }

void BSUtilInitStartupAllocator(int size) {
    delete g_pScriptMemStack;
    g_pScriptMemStack = new ("source/ai_script/bsutil.cpp:906") MemStack(size);
}
