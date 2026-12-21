// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerLeaderboard : public PackageHandler {
  public:
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    void fillNumString(const char *, int, bool);
    void fillNumGroupString(FEGroup *, const char *, int, bool);
    struct Player {
        char name[12];
        int deaths;
        int frags;
        int unknown_14;
        int side;
        int teamKills;
    };
    void drawPlayerData(int, const Player *);
    void drawTeamTotals(int, int, const Player *);
    int mode; // +0x50, 0 individual or 1/2 team modes.
};
