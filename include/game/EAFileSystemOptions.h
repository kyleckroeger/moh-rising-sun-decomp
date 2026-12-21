// AI-assisted layout inferred from filesys.cpp and FILESYS_getopts.
#ifndef GAME_EA_FILE_SYSTEM_OPTIONS_H
#define GAME_EA_FILE_SYSTEM_OPTIONS_H
struct FILESYSOPTSVIEW {
    int size;
    void* (*malloc)(const char*, int, int);
    int (*mfree)(void*);
    char* threadStack;
    int threadStackSize;
};
#endif
