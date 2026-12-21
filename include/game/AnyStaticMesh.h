#ifndef GAME_ANY_STATIC_MESH_H
#define GAME_ANY_STATIC_MESH_H
class CStaticMesh;
// A mesh slot whose type word is negative when empty.
class CAnyStaticMesh {
  public:
    int type;
    unsigned char storage[40];
    CStaticMesh *ptr();
    CAnyStaticMesh() { type = -1; }
    ~CAnyStaticMesh();
};
#endif
