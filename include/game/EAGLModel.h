#ifndef GAME_EAGL_MODEL_H
#define GAME_EAGL_MODEL_H
// AI-assisted runtime view based on GR8E69 model drawing. See docs/Rendering.md.
#include "EAGLTransform.h"
#include "VerbosityControl.h"
class SHAPE;
#include "EAGLBitField.h"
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
    class Variable {
      public:
        const char *name;
        unsigned short unknown04;
        unsigned short flags;
        unsigned int unknown08;
        void *data;
        bool IsModifiable() const;
    };
    class VariableTable {
      public:
        struct Iterator {
            Variable *variable;
            Iterator(Variable *p = 0) : variable(p) {}
            int operator!=(const Iterator &other) const {
                return variable != other.variable;
            }
            Variable &operator*() const { return *variable; }
            Iterator operator-(int n) const { return Iterator(variable - n); }
            Iterator operator+(int n) const { return Iterator(variable + n); }
        };
        Variable *variables;
        int count;
        Iterator begin() const { return Iterator(variables); }
        Iterator end() const { return Iterator(variables + count); }
        Iterator find_first(const char *) const;
        Iterator find_end(const char *) const;
    };
    VariableTable variableTable;
    unsigned int unknown08;
    MATRIX4 transform; // +0x0c
    COORD4 scale, translation;
    COORD4 boxMin, boxMax; // +0x6c; three components are used.
    COORD3 boundCenter; // +0x8c
    float boundRadius;  // +0x98
    int groupCount;
    const char **groupNames;  // +0xa0, indexed by the character mesh constructor
    Model *inherited, *independent, *relative, *next;
    unsigned int unknownb4[2];
    int *shapeDirectory; // +0xbc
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
            TAR *current() const;
            bool operator!=(const TAR_iterator &other) const;
        };
    };
    struct TARList;
    class ModelShape_iterator {
      public:
        ModelShape_iterator(int *, int);
        bool operator!=(const ModelShape_iterator &other) const { return record != other.record; }
        ModelShape_iterator &operator++();
        TARList operator*() const;
        int *record;
        int stride;
    };
    const char *GroupName(int i) const {
        if (i >= 0 && i < groupCount)
            return groupNames[i];
        return 0;
    }
    Group *GetGroup(int i) { return i < groupCount ? &groups[i + 1] : 0; }

    struct TARList {
        const char *name;
        int count, stride;
        char **items;
        EAGLInternal::BitField *mask;
        TARList() : name(0), count(0), stride(0), items(0), mask(0) {}
        TARList(int *entry, int offset) {
            name = (const char *)entry[0];
            count = entry[1];
            stride = offset;
            items = (char **)(entry + 2);
            mask = (EAGLInternal::BitField *)(items + count);
        }
        ModelShape::TAR_iterator begin() const {
            return ModelShape::TAR_iterator(items, 0, count, stride, mask);
        }
        ModelShape::TAR_iterator end() const {
            return ModelShape::TAR_iterator(items, count, count, stride, mask);
        }
        TAR &operator[](int i) const {
            return *ModelShape::TAR_iterator(items, i, count, stride, mask);
        }
    };
    ModelShape_iterator shapeEnd() const;
    void SetTextures(const char *);
    TARList GetTARList(const char *) const;

    // The first tested halfword is six bytes into the table.
    bool Visible(int i) const { return groups[i + 1].visible != 0; }
    void Optimize();
    void Draw(const MATRIX4 &);
    void Patch(Variation *);
    void CheckIfSafeToDelete();
    static const int DEFAULT_BASE_VERBOSITY = 4;
    static VerbosityControl sVerbosityControl;
};

// Defined after TARList, whose members therefore call them out of line.
inline Model::ModelShape::TAR_iterator::TAR_iterator(char **base, int first, int total, int offset,
                                                     EAGLInternal::BitField *bits)
    : items(base), index(first), count(total), stride(offset), mask(bits) {}

inline TAR &Model::ModelShape::TAR_iterator::operator*() const {
    int offset = mask->GetBit(index) ? stride : 0;
    return *(TAR *)(items[index] + offset);
}
}
#endif
