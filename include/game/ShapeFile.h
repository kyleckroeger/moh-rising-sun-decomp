// The EA shape library's interface and file layout, as the game's texture code uses them.
// Function names come from the symbol table; member names are inferred.
#ifndef GAME_SHAPE_FILE_H
#define GAME_SHAPE_FILE_H
#include "EAShape.h"
extern "C" char *SHAPE_name(const void *file, int index, char *name);

struct ShapeFile {
    unsigned char unknown00[8];
    int count;
    unsigned int unknown0c;
    struct Entry {
        char name[4]; // Not terminated.
        unsigned int offset;
    } entries[1]; // count of them; each shape is at its offset from the file's start.

    SHAPE *Shape(int index) { return (SHAPE *)((char *)this + ((int *)this)[5 + 2 * index]); }
};
#endif
