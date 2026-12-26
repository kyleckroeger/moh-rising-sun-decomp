// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#include "GameLoop.h"
#include "LevelAllocationScope.h"
#include "LoopScreen.h"
#include "SkyBox.h"
#include "SceneNode.h"

void TLT_UnLoadLevelRelocationFile();
void LoadLevelSettings();

void Gameloop_LoadLevel_Fixup_Phase08() {
    Gameloop_Progress(0.0f, "Skybox");
    LevelAllocationScope scope("Skybox");
    g_scene.SetSkyBox(CSkyBox::CreateInstance(g_screen));
}

void Gameloop_LoadLevel_Fixup_Phase09() {
    Gameloop_Progress(0.0f, "Unload Relocation");
    LevelAllocationScope scope("Unload Relocation");
    TLT_UnLoadLevelRelocationFile();
}

void Gameloop_LoadLevel_Fixup_Phase10() {
    Gameloop_Progress(0.0f, "World");
    LevelAllocationScope scope("World");
    LoadLevelSettings();
    Gameloop_AcquireCompartments(false);
    g_scene.SetWorld(g_pWorld);
}

// This callback is a single return in GR8E69.
void Gameloop_LoadLevel_Fixup_Phase11() {}
