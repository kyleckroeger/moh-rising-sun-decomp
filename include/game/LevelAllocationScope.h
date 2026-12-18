#ifndef GAME_LEVEL_ALLOCATION_SCOPE_H
#define GAME_LEVEL_ALLOCATION_SCOPE_H
extern "C" const char *DWI_getallocid();
extern "C" void DWI_setallocid(const char *);

class LevelAllocationScope {
  public:
    LevelAllocationScope(const char *id) {
        saved = DWI_getallocid();
        DWI_setallocid(id);
    }
    ~LevelAllocationScope() { DWI_setallocid(saved); }
    const char *saved;
};
#endif
