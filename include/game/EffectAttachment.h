// AI-assisted reconstruction of shared attachment lookup from GR8E69.
#ifndef GAME_EFFECT_ATTACHMENT_H
#define GAME_EFFECT_ATTACHMENT_H
#include "AnimObject.h"
#include "AttachableObject.h"
#include "StaticObject.h"
#include "CharacterSkeleton.h"

namespace EffectAttachment {
typedef CAttachableObject::AttachMesh Mesh;

// Use the first matching id. An empty table or a miss leaves the index negative.
inline int FindNode(Mesh **mesh, unsigned int id) {
    int index = -1;
    if ((*mesh)->nodeCount > 0) {
        int next = 0;
        while (next < (*mesh)->nodeCount) {
            int i = next;
            Mesh::Node *first = (*mesh)->nodes;
            if (id == (unsigned int)first[i].id) {
                index = i;
                break;
            }
            next = ++i;
        }
    }
    return index;
}

inline CMatrix *NodeMatrix(Mesh **mesh, int index, CMatrix *fallback) {
    if ((*mesh)->nodeCount > 0) {
        if (index < 0)
            return fallback;
        return &(*mesh)->nodes[index].matrix;
    }
    return fallback;
}

template <class Effect>
inline void Resolve(Effect &effect, ISceneNode &parent, unsigned int id) {
    CMatrix *fallback = 0;
    effect.attachMatrix = fallback;
    if (parent.AsStaticObject() && parent.AsStaticObject()->model) {
        // The parent is queried again after the search, even on a miss.
        int index = FindNode((Mesh **)parent.AsStaticObject()->model, id);
        effect.attachMatrix = NodeMatrix((Mesh **)parent.AsStaticObject()->model, index, fallback);
    } else if (parent.AsAnimObject()) {
        EALA::Character::Skeleton *skeleton = (EALA::Character::Skeleton *)&parent.AsAnimObject()->skeleton;
        int index = skeleton->FindJoint(id);
        if (index >= 0)
            effect.attachMatrix = &parent.AsAnimObject()->JointMatrices()[index];
    }
}
} // namespace EffectAttachment
#endif
