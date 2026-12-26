// The EA shape library's interface and file layout, as the game's texture code uses them.
// Function names come from the symbol table; member names are inferred.
#ifndef GAME_SHAPE_FILE_H
#define GAME_SHAPE_FILE_H
class SHAPE;
extern "C" char *SHAPE_name(void *shape, int index, char *name);
extern "C" int SHAPE_depth(void *shape);
extern "C" int SHAPE_size(void *shape);

struct ShapeFile {
    unsigned char unknown00[8];
    int count;
    unsigned char unknown0c[8];
    int firstOffset;

    SHAPE *Shape(int index) { return (SHAPE *)((char *)this + ((int *)this)[5 + 2 * index]); }
};
#endif
