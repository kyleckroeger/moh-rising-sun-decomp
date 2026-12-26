// AI-assisted reconstruction from GR8E69. A rectangle in normalized screen coordinates and its cached clip-to-view matrix.
// See docs/GameLoop.md.
#ifndef GAME_VIEWPORT_H
#define GAME_VIEWPORT_H
#include "CMatrix.h"
class CViewport {
  public:
    float left, top, right, bottom, width, height;
    int view;
    void SetRect(float left, float top, float right, float bottom);
    const CMatrix &GetTMClipToView() const;
    void SetView(int index) { view = index; }
    unsigned char unknown1c[4];
    CMatrix clipToView;
    int clipToViewValid;
    int dirty; // +0x64, set by a new rectangle and cleared once the EAGL viewport has it.
    unsigned char unknown68[8];
#ifdef GAME_WHOLE_FILE
    // Inferred: the original does no arithmetic here, so the right and bottom edges are the two
    // sizes. Every known use passes zero for the left and top edges.
    CViewport(float x = 0, float y = 0, float w = 0, float h = 0)
        : left(x), top(y), right(w), bottom(h), width(w), height(h), view(0), clipToViewValid(0), dirty(1) {}
    CViewport(const CViewport &source)
        : left(source.left), top(source.top), right(source.right), bottom(source.bottom), width(source.width),
          height(source.height), view(source.view), clipToView(source.clipToView),
          clipToViewValid(source.clipToViewValid), dirty(source.dirty) {}
#endif
    CViewport &operator=(const CViewport &source) {
        left = source.left;
        top = source.top;
        right = source.right;
        bottom = source.bottom;
        width = source.width;
        height = source.height;
        view = source.view;
        clipToView = source.clipToView;
        clipToViewValid = source.clipToViewValid;
        dirty = source.dirty;
        return *this;
    }
};
extern CViewport g_mpViewports[7];
extern CViewport g_viewport;
typedef char ViewportSizeCheck[sizeof(CViewport) == 0x70 ? 1 : -1];
#endif
