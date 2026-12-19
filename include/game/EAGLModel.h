#ifndef GAME_EAGL_MODEL_H
#define GAME_EAGL_MODEL_H
// AI-assisted runtime view based on GR8E69 model drawing. See docs/Rendering.md.
#include "EAGLTransform.h"
namespace EAGL {
class GeoPrim;
class Variation {
  public:
    int count;
    union Word {
        unsigned int *target;
        unsigned int value;
    } words[1]; // Variable-length pairs of destination address and value.
};
class Model {
  public:
    unsigned char unknown00[12];
    MATRIX4 transform; // +0x0c
    COORD4 scale, translation;
    unsigned char unknown6c[32];
    COORD3 boundCenter; // +0x8c
    float boundRadius;  // +0x98
    int groupCount;
    unsigned int unknowna0;
    Model *inherited, *independent, *relative, *next;
    unsigned int unknownb4[3];
    int variation;
    struct Group {
        unsigned short unknown, visible;
    } *groups;
    int enabled;
    union DrawWord {
        int count;
        GeoPrim *primitive;
    } *commands;
    Variation *patches;
    unsigned int unknownd4[2];
    unsigned int lastFrame;

    // The first tested halfword is six bytes into the table.
    bool Visible(int i) const { return groups[i + 1].visible != 0; }
    void Optimize();
    void Draw(const MATRIX4 &);
    void Patch(Variation *);
    void CheckIfSafeToDelete();
};
}
#endif
