// AI-assisted reconstruction from GR8E69. The game's labelled allocation: `new ("file:line") T` passes the place of the
// allocation to DWI_alloc. The original spelled it with a macro; the header's name is a project choice.
#ifndef GAME_DWI_NEW_H
#define GAME_DWI_NEW_H
extern "C" void *DWI_alloc(const char *, int, int);
inline void *operator new(unsigned int size, const char *label) { return DWI_alloc(label, size, 1024); }
#endif
