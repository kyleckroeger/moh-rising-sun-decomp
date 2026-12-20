#ifndef GAME_COMPARTMENT_GEOMETRY_H
#define GAME_COMPARTMENT_GEOMETRY_H

struct PrimerTable {
    int unknown00;
    int count;
    int end;
    struct Range {
        int unknown00;
        int start;
    } ranges[1];
};

class VariableMap {
  public:
    int capacity() const;
    static int index(int, int);
    int count;
    int used;
    unsigned int **slots;
    void Record(int number, int side, unsigned int *value) {
        slots[index(number, side)] = value;
        ++used;
    }
};
extern VariableMap *g_pGeomExtMap;
#endif
