// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#ifndef GAME_LOOP_VIEWPORT_H
#define GAME_LOOP_VIEWPORT_H
#include "CMatrix.h"
class CViewport {
  public:
    float left, top, right, bottom, width, height;
    int view;
    void SetRect(float, float, float, float);
    void SetView(int index) { view = index; }
    unsigned char unknown1c[4];
    CMatrix transform;
    int field60, field64;
    unsigned char unknown68[8];
#ifdef GAME_WHOLE_FILE
    // Inferred: the original does no arithmetic here, so the right and bottom edges are the two
    // sizes. Every known use passes zero for the left and top edges.
    CViewport(float x = 0, float y = 0, float w = 0, float h = 0)
        : left(x), top(y), right(w), bottom(h), width(w), height(h), view(0), field60(0), field64(1) {}
    CViewport(const CViewport &source)
        : left(source.left), top(source.top), right(source.right), bottom(source.bottom), width(source.width),
          height(source.height), view(source.view), transform(source.transform), field60(source.field60),
          field64(source.field64) {}
#endif
    CViewport &operator=(const CViewport &source) {
        left = source.left;
        top = source.top;
        right = source.right;
        bottom = source.bottom;
        width = source.width;
        height = source.height;
        view = source.view;
        transform = source.transform;
        field60 = source.field60;
        field64 = source.field64;
        return *this;
    }
};
extern CViewport g_mpViewports[7];
extern CViewport g_viewport;
typedef char LoopViewportSize[sizeof(CViewport) == 0x70 ? 1 : -1];
#endif
