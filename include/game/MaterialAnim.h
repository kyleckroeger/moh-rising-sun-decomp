// AI-assisted reconstruction from GR8E69. The moving textures of one material of a mesh image. The class and Update
// are named in the symbols; member names are inferred from CStaticMesh::Init, which reads the record in place.
// Read <vector> first.
#ifndef GAME_MATERIAL_ANIM_H
#define GAME_MATERIAL_ANIM_H
class MaterialAnim {
  public:
    void Update(float);
    unsigned int unknown00[4];
    unsigned int updateFrame;           // +0x10
    _STL::vector<void *> *bindings;     // +0x14: the matrices of the model's "MatAnim" variables.
    int part, group, index, count;      // The model, its group and the variable's number, then the entries.
    struct Entry {
        unsigned int words[7];
    } entries[1]; // Variable length.
};
struct MaterialAnimList {
    int count;
    MaterialAnim *anims[1];
};
typedef char CheckMaterialAnimSize[sizeof(MaterialAnim) == 68 ? 1 : -1];
#endif
