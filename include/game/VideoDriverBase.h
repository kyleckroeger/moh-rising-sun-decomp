#ifndef GAME_VIDEO_DRIVER_BASE_H
#define GAME_VIDEO_DRIVER_BASE_H
#pragma interface
// The base vtable is supplied by a separate RCMP unit.
#include "Rcmp.h"

namespace RCMP {

class VIDEO_DRIVER {
public:
    VIDEO_DRIVER(DECODER *d) : decoder(d) {}
    virtual ~VIDEO_DRIVER() {}
    virtual void SetPosition(float, float, float) = 0;
    virtual void SetScale(float, float) = 0;
    virtual void Draw(FRAME *) = 0;
    virtual void ReDraw() = 0;
    virtual void CompleteDraw() {}

    DECODER *decoder;
};

}

#endif
