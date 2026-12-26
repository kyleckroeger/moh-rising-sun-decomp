// AI-assisted GR8E69 interface. See docs/research/base-destructors.md.
#ifndef GAME_MOHLOADERBASE_H
#define GAME_MOHLOADERBASE_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
class MohLoader {
public:
    MohLoader(bool valid);
    static MohLoader *Instance();
    static void *GameData();
    virtual void Initialize() = 0;
    virtual void InitVideo() = 0;
    virtual void LoadModule(const char *name) = 0;
    virtual void ValidateGameData() = 0;
    virtual ~MohLoader() {}
    virtual void InvalidateGameData() = 0;

    int tvFormat;                // +0x00
    char loadingScreen[80];     // +0x04, RestartGame copies up to 79 characters.
    bool gameDataValid;          // +0x54
    int unknown58;               // +0x58
    int resetEnabled;            // +0x5c
};
#endif
