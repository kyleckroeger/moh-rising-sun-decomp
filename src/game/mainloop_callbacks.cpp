// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#include "GameLoop.h"

void Gameloop_LoadLevel_Fixup_Phase02();
void Gameloop_LoadLevel_Fixup_Phase03();
void Gameloop_LoadLevel_Fixup_Phase04();
void Gameloop_LoadLevel_Fixup_Phase05();
void Gameloop_LoadLevel_Fixup_Phase08();
void Gameloop_LoadLevel_Fixup_Phase09();
void Gameloop_LoadLevel_Fixup_Phase06();
void Gameloop_LoadLevel_Fixup_Phase07();
void Gameloop_LoadLevel_Fixup_Phase10();
void Gameloop_LoadLevel_Fixup_Animation();
void Gameloop_LoadLevel_Fixup_Phase11();

FixupCallback g_FixupCallbacks[11] = {
    {1, Gameloop_LoadLevel_Fixup_Phase02},
    {1, Gameloop_LoadLevel_Fixup_Phase03},
    {1, Gameloop_LoadLevel_Fixup_Phase04},
    {1, Gameloop_LoadLevel_Fixup_Phase05},
    {1, Gameloop_LoadLevel_Fixup_Phase08},
    {1, Gameloop_LoadLevel_Fixup_Phase09},
    {1, Gameloop_LoadLevel_Fixup_Phase06},
    {1, Gameloop_LoadLevel_Fixup_Phase07},
    {1, Gameloop_LoadLevel_Fixup_Phase10},
    {1, Gameloop_LoadLevel_Fixup_Animation},
    {1, Gameloop_LoadLevel_Fixup_Phase11},
};

extern int g_LoopState;

int Gameloop_QueryState() { return g_LoopState; }
