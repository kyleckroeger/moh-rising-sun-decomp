// A colour that starts cleared. The front end and the loading screen construct arrays of four before drawing a quad without
// a texture; other users of EAGL::Colour do not clear theirs. The name is inferred.
#ifndef GAME_FENG_COLOUR_H
#define GAME_FENG_COLOUR_H
#include "EAGLGeoPrimState.h"

struct FengColour : EAGL::Colour {
    FengColour() { packed = 0; }
};
#endif
