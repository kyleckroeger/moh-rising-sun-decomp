// AI-assisted reconstruction from GR8E69. The moving textures of one material of a mesh image. The class and Update
// are named in the symbols; member names are inferred from CStaticMesh::Init, which reads the record in place.
// Read <vector> first.
#ifndef GAME_MATERIAL_ANIM_H
#define GAME_MATERIAL_ANIM_H
class MaterialAnim {
  public:
    void Update(float);
    float rate;                         // +0x00
    int mode;                           // +0x04: 1 repeats, 2 goes back and forth and 3 stands still.
    int reverse;                        // +0x08: set on the way back of mode 2.
    float frame;                        // +0x0c
    unsigned int updateFrame;           // +0x10
    _STL::vector<void *> *bindings;     // +0x14: the matrices of the model's "MatAnim" variables, CMatrix each.
    int part, group, index, count;      // The model, its group and the variable's number, then the entries.
    struct Key {
        float u, v, scaleU, scaleV, x, y, z;
    } entries[1]; // Variable length.
};
struct MaterialAnimList {
    int count;
    MaterialAnim *anims[1];
};
typedef char CheckMaterialAnimSize[sizeof(MaterialAnim) == 68 ? 1 : -1];
#endif
