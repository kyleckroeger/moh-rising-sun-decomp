// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
// Runs a script's own behavior. Type 5.
#ifndef GAME_CSCRIPTED_BEHAVIOR_H
#define GAME_CSCRIPTED_BEHAVIOR_H
#include "CBehavior.h"

class CScriptedBehavior : public CBehavior {
  public:
    CScriptedBehavior();
    virtual ~CScriptedBehavior();
    virtual float GetCurrentHeuristicScore();
    virtual int GetHeuristicUpdateFrequency();
    virtual int UpdateHeuristicScore();
    virtual int StartBehavior();
    virtual void StopBehavior(bool);
    virtual void ReleaseResources();
    virtual int GetCapabilities(ECapability);
    virtual int GetType();
    virtual BSObject *GetScriptObject();
    void SetAllowedHighLevelState(EAIHighLevelState);
    void SetCapability(ECapability, bool);
    void StartScript(BSObject *);
    void StopScript();
    BSObject *script;        // +0x10
    BSObject *pendingScript; // +0x14; started when StopBehavior ends the current script.
    int scriptActive;        // +0x18; makes the behavior score at all.
    int scoreChanged;        // +0x1c; read and cleared by UpdateHeuristicScore.
    int capabilities[11];    // +0x20; indexed by ECapability.
    int scriptedType;        // +0x4c; read and written by the scripted-behavior type built-ins.
    int allowedStateMask;    // +0x50; bit per high-level state; 0xffff allows every state.
    unsigned char unknown54[12];
};

#endif
