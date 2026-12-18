#ifndef GAME_LOOP_SCREEN_H
#define GAME_LOOP_SCREEN_H
#include "Screen.h"
class CCamera;
class CViewport;
class CScreenEAGL : public CScreen {
  public:
    void PureSlot2(); // Shutdown__11CScreenEAGL in the platform table.
    CDrawContext *GetOrthographicDrawContext() const;
    int Wait();
    void DeleteDrawContext(CDrawContext *) const;
    CDrawContext *NewDrawContext(const CCamera &, const CViewport &) const;
};
extern CScreenEAGL g_screen;
#endif
