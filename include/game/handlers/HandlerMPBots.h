// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerMPBots : public PackageHandler {
  public:
    int Init(const char *);
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    int WhichFlag(int);
    static int IsSkinUnlocked(int, int);
    static void ValidateSkin(char *, int, PackageHandler *, int);
    void SetOptionsProperties();
    // Names inferred from the snapshot taken when the menu opens.
    int savedBots, savedPlayers;
    struct BotSlot {
        signed char skin;
        int human;
    } savedSlots[8];
    struct PlayerSlot {
        signed char skin, team;
    } savedSkins[4];
};
