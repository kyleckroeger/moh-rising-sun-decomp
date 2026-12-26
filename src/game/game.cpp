// AI-assisted reconstruction from GR8E69 game.cpp. See docs/GameLoop.md.
#pragma implementation "Game.h"
#pragma implementation "MohGame.h"
#include "MohGame.h"

MohGame g_MohGame;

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
