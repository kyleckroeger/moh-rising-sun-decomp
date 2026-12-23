// AI-assisted GR8E69 constructor view of a viewport. See docs/GameLoop.md.
// LoopViewport.h is the view for ordinary use. This one has the inline constructor, which the screen
// constructor and the start-up of mainloop.cpp both expand. The structure name is descriptive.
#ifndef GAME_VIEWPORT_CONSTRUCTION_H
#define GAME_VIEWPORT_CONSTRUCTION_H
#include "MovingNodeConstruction.h"

struct ViewportConstruction {
    float left, top, right, bottom, width, height;
    int view;
    int unknown1c;
    ActorTransform clipToView;
    int clipToViewValid;
    int field64;
    unsigned char unknown68[8];
    // Inferred: the original does no arithmetic here, so the right and bottom edges are the two
    // sizes. Every known use passes zero for the left and top edges.
    ViewportConstruction(float x = 0, float y = 0, float w = 0, float h = 0)
        : left(x), top(y), right(w), bottom(h), width(w), height(h), view(0), clipToViewValid(0), field64(1) {}
};
typedef char ViewportConstructionSizeCheck[sizeof(ViewportConstruction) == 0x70 ? 1 : -1];
#endif
