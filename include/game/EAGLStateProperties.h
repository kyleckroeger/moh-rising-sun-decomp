#ifndef GAME_EAGL_STATE_PROPERTIES_H
#define GAME_EAGL_STATE_PROPERTIES_H
// The text form of a primitive state's properties. state.cpp reads the GameCube's own and passes the others on. The header
// and its two inline functions are inferred: their strings start state.cpp's pool, although it has no colours to read.
#include "EAGLGeoPrimState.h"
#include "EAGLPropertyParser.h"
#include <stdlib.h>
#include <stdio.h>

namespace EAGLInternal {
inline bool ParseBool(const char *s) { return strcmp(s, "true") == 0; }
inline EAGL::Colour ParseColour(const char *s) {
    EAGL::Colour c;
    sscanf(s, "0x%x", &c.packed);
    return c;
}
int StringToCommonStateEnum(const char *);
int StringToPlatformStateEnum(const char *);
void HandleDefaultStateProp(EAGL::GeoPrimState &, const Property &);
}
#endif
