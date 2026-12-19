// Codex-assisted adaptation from Frontline src/game/bsmachin.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#include "ScriptRuntime.h"
#include "ScriptBuiltins.h"

extern void (*g_bocfOpCodeFuncs[33])();

int BSExecuteThread(BSObject *object, BSMachineThread_struct *thread) {
    BSObject *savedObject = g_pBSObject;
    BSMachineThread_struct *savedThread = g_pbmtThread;
    int **savedCodeBase;
    int *savedStackTop;
    int *savedFrame;
    int *savedIP;
    int *savedGlobals;
    int savedBIFIndex;
    BSStateView **savedStates;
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
