// AI-assisted adaptation of Frontline src/game/compartment.cpp (CC0). See docs/Rendering.md.
#ifdef DECOMP_COMPARE
#include "profile.h"
#include <vector>
#include "Compartment.h"
#include "PartitionNodes.h"
#include "EAGLModel.h"

void CCompartment::HideNodes(PartitionNode *node) {
    if (node->words[1] & 0x800) {
        switch (node->words[0]) {
        case 0: {
            BranchNode *branch = (BranchNode *)node;
            if (branch->children[0]) {
                HideNodes((PartitionNode *)branch->children[0]);
            }
            if (branch->children[1]) {
                HideNodes((PartitionNode *)branch->children[1]);
            }
            break;
        }
        case 1: {
            LeafNode::Table *table = ((LeafNode *)node)->table;
            int count = models.end() - models.begin();
            for (int part = 0; part < count; ++part) {
                LeafNode::Group *group = ((LeafNode::Group **)table)[1 + part];
                EAGL::Model *model = models.begin()[part];
                if (!group) {
                    continue;
                }
                for (int i = 0; i < group->count; i++) {
                    model->GetGroup(group->records[i].words[0])->visible = 0;
                }
            }
            break;
        }
        }
        node->words[1] &= ~0x800;
    }
}

#endif
