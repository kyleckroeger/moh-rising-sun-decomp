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

extern "C" int DWI_free(void *);

class VariableMap {
  public:
    VariableMap(int n) : count(n), used(0), slots(0) {}
    void Free() {
        count = 0;
        used = 0;
        DWI_free(slots);
        slots = 0;
    }
    ~VariableMap() { Free(); }
    unsigned int *slot(int number, int side) { return slots[index(number, side)]; }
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
