// AI-assisted reconstruction from GR8E69. See docs/TriggerObject.md.
#include "Proximity.h"

void PatchUpPropBSPTreeLeaf(char *, _PropBSPLeaf *);

void PatchUpPropBSPTreeNode(char *base, _PropBSPNode *node) {
    unsigned int offset = (unsigned int)node->lower;
    node->lower = base + offset;
    offset = (unsigned int)node->upper;
    node->upper = base + offset;

    if (node->lowerIsLeaf)
        PatchUpPropBSPTreeLeaf(base, (_PropBSPLeaf *)node->lower);
    else
        PatchUpPropBSPTreeNode(base, (_PropBSPNode *)node->lower);
    if (node->upperIsLeaf)
        PatchUpPropBSPTreeLeaf(base, (_PropBSPLeaf *)node->upper);
    else
        PatchUpPropBSPTreeNode(base, (_PropBSPNode *)node->upper);
}

// Each empty list points back to its own pointer slot.
void PatchUpPropBSPTreeLeaf(char *base, _PropBSPLeaf *leaf) {
    unsigned int offset = (unsigned int)leaf->indices;
    unsigned int indexCount = leaf->count;
    leaf->indices = indexCount ? (unsigned short *)(base + offset) : (unsigned short *)&leaf->indices;

    // This entry uses its own offset as the presence test.
    offset = (unsigned int)leaf->field2c;
    leaf->field2c = offset ? (void *)(base + offset) : (void *)&leaf->field2c;

    offset = (unsigned int)leaf->field28;
    unsigned int count06 = leaf->count06;
    leaf->field28 = count06 ? (void *)(base + offset) : (void *)&leaf->field28;

    offset = (unsigned int)leaf->field1c;
    unsigned int count08 = leaf->count08;
    leaf->field1c = count08 ? (void *)(base + offset) : (void *)&leaf->field1c;

    offset = (unsigned int)leaf->field24;
    unsigned int count04 = leaf->count04;
    leaf->field24 = count04 ? (void *)(base + offset) : (void *)&leaf->field24;
}
