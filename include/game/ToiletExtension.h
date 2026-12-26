#ifndef GAME_TOILET_EXTENSION_H
#define GAME_TOILET_EXTENSION_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
class TLT_FindExtData {
public:
    TLT_FindExtData() { Reset(); }
    // Compiled on its own because the constructor, which calls it, comes first.
    void Reset() {
        name[0] = 0;
        extension[0] = 0;
        index = 0;
        extensionLength = 0;
    }
    void SetExt(char *ext);
    bool MatchExtension(const char *entry);

    char name[256];      // +0x000
    char extension[256]; // +0x100
    int extensionLength; // +0x200
    int index;           // +0x204
};
bool TLT_FindNextExtension(TLT_FindExtData &data);

bool TLT_FindFirstExtension(TLT_FindExtData &, char *);
#endif
