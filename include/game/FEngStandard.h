// The header every FEng file starts with. The file name and line come from the string its inline stores in
// each file's pool; no caller survives, so the function's name is a project choice.
#ifndef GAME_FENG_STANDARD_H
#define GAME_FENG_STANDARD_H
extern "C" void *DWI_alloc(const char *, int, int);
#ifdef GAME_WHOLE_FILE
inline void *FEngAllocate(unsigned int size) { return DWI_alloc("source/FEngine/FEngStandard.h:25", size, 256); }
#endif
inline void *operator new[](unsigned int size, const char *label) { return DWI_alloc(label, size, 256); }
#endif
