// AI-assisted GR8E69 reconstruction. See docs/GameLoop.md.
#include "MohGame.h"

Game::Game() {}
Game::~Game() {}

Game *Game::GetSingleton() {
    return &g_MohGame;
}

MohGame::MohGame() {}
MohGame::~MohGame() {}

void MohGame::Init() {
    background.Init(3, 0x18000);
    background.SetName("Background");
}

void MohGame::DeInit() {
    background.DeInit();
}

Thread *MohGame::GetBackgroundThread() {
    return &background;
}
