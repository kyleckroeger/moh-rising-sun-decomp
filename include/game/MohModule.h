#ifndef GAME_MOH_MODULE_H
#define GAME_MOH_MODULE_H
// GR8E69 Moh3.cpp, AI-assisted. Only the fields read by both LoadModule overloads.
struct ModuleSection {
    unsigned char unknown00[4];
    int fileOffset;     // +0x04
    char *address;      // +0x08
    unsigned char unknown0c[4];
    unsigned int fileSize; // +0x10
    int memorySize;     // +0x14
    unsigned char unknown18[8];
};
struct ModuleImage {
    unsigned char unknown00[0x18];
    void (*entry)();    // +0x18
    int sectionTable;   // +0x1c
    unsigned char unknown20[0x2c - 0x20];
    short sectionCount; // +0x2c
};

#endif
