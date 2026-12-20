// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#ifndef GAME_LEVEL_PLAYER_H
#define GAME_LEVEL_PLAYER_H
#include "GameSettings.h"

// Only these words are cleared for each node in Gameloop_Restart.
struct NodeLinks {
    unsigned char unknown_0[24];
    int field18, field1c;
    void ResetLinks() { field18 = 0; field1c = 0; }
};

// The word at +56 is reset in both g_BSGOPlayer and each player at +0x10e0.
struct ScriptPlayerView {
    unsigned char unknown00[56];
    int field38;
    void Reset() { field38 = 0; }
};
extern ScriptPlayerView g_BSGOPlayer;

class CHeadsUpDisplay;
// Standalone view bounded by the allocation in Phase07.
class CPlayerObject {
  public:
    void *operator new(unsigned int);
    CPlayerObject();
    void Init();
    void SetFinishedLevelData();
    void ReInit();
    void InitMultiplayer(SMPPlayerData *, bool);
    NodeLinks links;
    unsigned char unknown20[0xe30 - 32];
    float fov;
    unsigned char unknown_e34[0x10d8 - 0xe34];
    int viewWord;
    int playerIndex;
    ScriptPlayerView script;
    unsigned char unknown111c[0x1150 - 0x111c];
    unsigned char camera[0x2c0]; // +0x1150, through the start of the HUD.
    unsigned char hudStorage[0x1c28 - 0x1410]; // Extent includes unknown bytes after the HUD.
    int letterbox;
    unsigned char unknown1c2c[0x1c50 - 0x1c2c];
    CHeadsUpDisplay &Hud() { return *(CHeadsUpDisplay *)hudStorage; }
    CPlayerObject *field_1c50;
    unsigned char unknown1c54[0x1f20 - 0x1c54];
};

extern CPlayerObject *g_pPlayers[4];
typedef char LevelPlayerSize[sizeof(CPlayerObject) == 0x1f20 ? 1 : -1];
#endif
