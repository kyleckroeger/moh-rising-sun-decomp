// AI-assisted reconstruction from GR8E69; see docs/SceneObjects.md. The class and method names come from the symbols.
#ifndef GAME_ANY_STATIC_MESH_H
#define GAME_ANY_STATIC_MESH_H
#include "StaticMesh.h"
// A mesh slot: type 0 holds a CStaticMesh and bit 1 marks a CStaticAnimMesh; negative when empty.
class CAnyStaticMesh {
  public:
    CAnyStaticMesh() { type = -1; }
    ~CAnyStaticMesh() {
        if (ptr())
            ptr()->~CStaticMesh();
        type = -1;
    }
    void InitMesh(void *, bool);
    void InitAnim(int, int);
    void InitFrame(int, void *, bool);
    int numFrames() const;
    int ticksPerFrame() const;
    CStaticMesh *ptr();
    int type;
    unsigned char storage[40];
};
#ifdef GAME_WHOLE_FILE
inline CStaticMesh *CAnyStaticMesh::ptr() { return type < 0 ? 0 : (CStaticMesh *)storage; }
#endif
#endif
