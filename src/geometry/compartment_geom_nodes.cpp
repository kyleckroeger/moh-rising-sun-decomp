// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#include "profile.h"
#include <vector>
#include "Compartment.h"
#include "CompartmentGeometry.h"
#include "PartitionNodes.h"

void CCompartment::InitGeomExt(PartitionNode *node, int part, EAGL::Model *model, int &count) {
    switch (node->words[0]) {
    case 0:
    default: {
        BranchNode *branch = (BranchNode *)node;
        if (branch->children[0])
            InitGeomExt((PartitionNode *)branch->children[0], part, model, count);
        if (branch->children[1])
            InitGeomExt((PartitionNode *)branch->children[1], part, model, count);
        break;
    }
    case 1: {
        LeafNode::Table *table = ((LeafNode *)node)->table;
        unsigned offset = part * sizeof(*table->groups);
        LeafNode::Group *group = ((LeafNode::Group **)((char *)table + offset))[1];
        if (!group)
            return;
        count += group->count * 2;
        for (int i = 0; i < group->count; ++i) {
            unsigned int *words = group->records[i].words;
            g_pGeomExtMap->Record(words[0], 0, &words[3]);
            g_pGeomExtMap->Record(words[0], 1, &words[4]);
        }
        break;
    }
    }
}
