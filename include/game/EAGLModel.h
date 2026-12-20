#ifndef GAME_EAGL_MODEL_H
#define GAME_EAGL_MODEL_H
// AI-assisted runtime view based on GR8E69 model drawing. See docs/Rendering.md.
#include "EAGLTransform.h"
class SHAPE;
namespace EAGLInternal { class BitField; }
namespace EAGL {
class TAR;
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
    const char **groupNames;  // +0xa0, indexed by the character mesh constructor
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

    // Character mesh lookups and texture bindings. See docs/research/character-mesh.md.
    class ModelShape {
      public:
        class TAR_iterator {
          public:
            TAR_iterator(char **, int, int, int, EAGLInternal::BitField *);
            TAR &operator*() const;
            char **items;
            int index, count, stride;
            EAGLInternal::BitField *mask;
        };
    };
    const char *GroupName(int i) const {
        if (i >= 0 && i < groupCount)
            return groupNames[i];
        return 0;
    }
    Group *GetGroup(int i) { return i < groupCount ? &groups[i + 1] : 0; }

    struct TARList {
        unsigned int unknown;
        int count, stride;
        char **items;
        EAGLInternal::BitField *mask;
        TARList() : unknown(0), count(0), stride(0), items(0), mask(0) {}
        TAR &operator[](int i) const {
            return *ModelShape::TAR_iterator(items, i, count, stride, mask);
        }
    };
    TARList GetTARList(const char *) const;

    // The first tested halfword is six bytes into the table.
    bool Visible(int i) const { return groups[i + 1].visible != 0; }
    void Optimize();
    void Draw(const MATRIX4 &);
    void Patch(Variation *);
    void CheckIfSafeToDelete();
};
}
#endif
