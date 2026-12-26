// One row of the multiplayer score table that CHeadsUpDisplay::DrawFragCount fills and sorts. The type's name comes from
// the sort's symbol; member names are inferred.
#ifndef GAME_SCORE_INFO_H
#define GAME_SCORE_INFO_H
struct ScoreInfo {
    char name[11] __attribute__((aligned(4)));
    unsigned char team;      // +0x0b
    int score;               // +0x0c
    signed char localPlayer; // +0x10; the player's index, or -1 for everyone but the display's own player.
    bool operator<(const ScoreInfo &other) const { return score > other.score; }
};
#endif
