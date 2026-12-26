// AI-assisted reconstruction from GR8E69. CGraph interpolates between input/output pairs; the bots rate weapons and
// aim with it. Class and method names come from the symbol table; member names are inferred.
#ifndef GAME_GRAPH_H
#define GAME_GRAPH_H
// The lookup reads input/output pairs at an eight-byte stride.
struct SGraphPair {
    float x, y;
};
class CGraph {
public:
    CGraph();
    float GetValue(float);
    void Set(SGraphPair *, unsigned int);
    SGraphPair *points;
    unsigned int count;
};
#endif
