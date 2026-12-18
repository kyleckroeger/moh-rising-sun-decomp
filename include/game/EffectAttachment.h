// AI-assisted reconstruction of shared attachment lookup from GR8E69.
#ifndef GAME_EFFECT_ATTACHMENT_H
#define GAME_EFFECT_ATTACHMENT_H
#include "SceneObjects.h"
#include "CharacterSkeleton.h"

namespace EffectAttachment {
typedef CAttachableObject::AttachMesh Mesh;

// Use the first matching id. An empty table or a miss leaves the index negative.
inline int FindNode(Mesh **mesh, unsigned int id) {
    int index = -1;
    if ((*mesh)->nodeCount > 0) {
        for (int i = 0; i < (*mesh)->nodeCount; ++i) {
            Mesh::Node *first = (*mesh)->nodes;
            if (id == (unsigned int)first[i].id) {
                index = i;
                break;
            }
        }
    }
    return index;
}

inline CMatrix *NodeMatrix(Mesh **mesh, int index) {
    if ((*mesh)->nodeCount > 0) {
        CMatrix *result = 0;
        if (index >= 0)
            result = &(*mesh)->nodes[index].matrix;
        return result;
    }
    return 0;
}

template <class Effect>
inline void Resolve(Effect &effect, ISceneNode &parent, unsigned int id) {
    effect.attachMatrix = 0;
    if (parent.AsStaticObject() && parent.AsStaticObject()->model) {
        // The parent is queried again after the search, even on a miss.
        int index = FindNode((Mesh **)parent.AsStaticObject()->model, id);
        effect.attachMatrix = NodeMatrix((Mesh **)parent.AsStaticObject()->model, index);
    } else if (parent.AsAnimObject()) {
        EALA::Character::Skeleton *skeleton = (EALA::Character::Skeleton *)parent.AsAnimObject()->skeleton;
        int index = skeleton->FindJoint(id);
        if (index >= 0)
            effect.attachMatrix = &parent.AsAnimObject()->JointMatrices()[index];
    }
}
} // namespace EffectAttachment
#endif
